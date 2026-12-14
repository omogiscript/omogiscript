// client/sidebar.js
// The OmogiScript view in the Activity Bar: Packages (omogi.json + `Osengine pkg ...`) and Environment.
const vscode = require('vscode');
const fs = require('fs');
const path = require('path');
const { execFile } = require('child_process');
const engineLib = require('../shared/engine');

const cfg = () => vscode.workspace.getConfiguration('omogiscript');
const workspaceRoot = () => ((vscode.workspace.workspaceFolders || [])[0] || {}).uri?.fsPath;

// The folder holding omogi.json: above the open file first, then the workspace folder.
function projectRoot() {
  const doc = (vscode.window.activeTextEditor || {}).document;
  const ws = workspaceRoot();
  let dir = doc && doc.uri.scheme === 'file' ? path.dirname(doc.uri.fsPath) : ws;
  for (; dir; dir = path.dirname(dir)) {
    if (fs.existsSync(path.join(dir, 'omogi.json'))) return dir;
    if (path.dirname(dir) === dir) break;
  }
  return ws && fs.existsSync(path.join(ws, 'omogi.json')) ? ws : null;
}

// omogi.json may hold // and /* */ comments and trailing commas.
function parseManifest(text) {
  const plain = text.replace(/("(?:\\.|[^"\\])*")|\/\/[^\n]*|\/\*[\s\S]*?\*\//g, (m, str) => str || '')
    .replace(/("(?:\\.|[^"\\])*")|,(?=\s*[}\]])/g, (m, str) => str || '');
  return JSON.parse(plain);
}

function node(label, opts = {}) {
  const item = new vscode.TreeItem(label, vscode.TreeItemCollapsibleState.None);
  if (opts.icon) item.iconPath = new vscode.ThemeIcon(opts.icon);
  item.description = opts.description;
  item.tooltip = opts.tooltip;
  item.contextValue = opts.context;
  item.alias = opts.alias;
  if (opts.command) item.command = { command: opts.command, title: label };
  return item;
}

// `pkg tree --json` -> { dependencies: [{ alias, version, problem }] }. An older engine prints text: no status then.
function engineStatusFor(root) {
  const res = engineLib.resolveEngine({ setting: cfg().get('enginePath', ''), workspaceRoot: workspaceRoot() || root });
  if (!res.found) return Promise.resolve(new Map());
  return new Promise(done => execFile(res.exe, ['pkg', 'tree', '--json'], { cwd: root, timeout: 5000, windowsHide: true }, (err, stdout) => {
    try { done(new Map(JSON.parse(stdout).dependencies.map(d => [d.alias, d]))); }
    catch (e) { done(new Map()); }
  }));
}

async function packageItems() {
  const root = projectRoot();
  if (!root) return [];   // the welcome text offers "Create a project"
  let m;
  try { m = parseManifest(fs.readFileSync(path.join(root, 'omogi.json'), 'utf8')); }
  catch (e) { return [node('omogi.json could not be read', { icon: 'warning', tooltip: e.message })]; }
  const status = await engineStatusFor(root);
  const out = [node(m.name || path.basename(root), { icon: 'package', description: m.version })];
  for (const [section, note] of [['dependencies', ''], ['devDependencies', 'dev ']]) {
    for (const [alias, dep] of Object.entries(m[section] || {})) {
      const d = typeof dep === 'string' ? { version: dep } : dep || {};
      const st = status.get(alias) || {};
      const missing = d.path && !fs.existsSync(path.resolve(root, d.path));
      const problem = st.problem || (missing ? 'missing' : '');
      out.push(node(alias, {
        icon: problem ? 'warning' : d.path ? 'folder' : 'cloud',
        description: note + (problem ? problem + ': ' : '') + (d.path || st.version || d.version || d.url || ''),
        tooltip: JSON.stringify(dep, null, 2), context: 'omogiDependency', alias
      }));
    }
  }
  return out;
}

async function environmentItems() {
  const ws = workspaceRoot();
  if (!ws) return [node('Open a folder first', { icon: 'info' })];
  const res = engineLib.resolveEngine({ setting: cfg().get('enginePath', ''), workspaceRoot: ws });
  const info = res.found ? await engineLib.engineVersion(res.exe, ws) : null;
  const debug = engineLib.findDebugEngine({ setting: cfg().get('debugEnginePath', ''), workspaceRoot: ws, engineExe: res.exe });
  return [
    node(res.found ? 'Engine' : 'Engine not found', { icon: res.found ? 'check' : 'warning',
      description: res.found ? (info && info.version) || res.exe : 'click to select', tooltip: res.exe, command: 'omogiscript.selectEngine' }),
    ...(debug ? [node('Debug engine', { icon: 'debug-alt', description: 'available', tooltip: debug })] : []),
    node('Set up target tools...', { icon: 'tools', command: 'omogiscript.setup' }),
    node('Build for target...', { icon: 'globe', command: 'omogiscript.buildTarget' }),
    node('Open log folder', { icon: 'folder-opened', command: 'omogiscript.openLogs' })
  ];
}

// host: { resolveEngine, engineNotFound, startTask } from run.js
function activate(context, host) {
  const changed = new vscode.EventEmitter();
  const provider = items => ({ onDidChangeTreeData: changed.event, getTreeItem: i => i, getChildren: i => (i ? [] : items()) });
  const refresh = () => changed.fire();

  async function pkg(args, cwd = projectRoot()) {
    if (!cwd) { vscode.window.showWarningMessage('No omogi.json found. Create a project first.'); return; }
    let eng = host.resolveEngine(cwd);
    if (!eng.found) eng = host.resolveEngine(workspaceRoot() || cwd);
    if (!eng.found && !(await host.engineNotFound(eng))) return;
    if (!eng.found) eng = host.resolveEngine(workspaceRoot() || cwd);
    const execution = await host.startTask('OmogiScript pkg ' + args[0], eng.exe, ['pkg', ...args], cwd);
    const done = vscode.tasks.onDidEndTaskProcess(e => { if (e.execution === execution) { done.dispose(); refresh(); } });
  }

  // "Create OmogiScript Project / Library" (Explorer welcome buttons and the Command Palette): pick a parent folder, name it,
  // let the engine write omogi.json + src/ (`pkg init [--lib]`), then open the new folder. The same files are written by hand
  // when no engine can be found, so the button works before the engine is installed.
  async function createProject(lib) {
    const pick = await vscode.window.showOpenDialog({ canSelectFolders: true, canSelectFiles: false, canSelectMany: false,
      openLabel: 'Create here', title: lib ? 'Where should the new library go?' : 'Where should the new project go?' });
    if (!pick || !pick[0]) return;
    const name = await vscode.window.showInputBox({
      title: lib ? 'New OmogiScript library' : 'New OmogiScript project', prompt: 'Name (letters, digits, _, - and .)', value: lib ? 'mylib' : 'myapp', ignoreFocusOut: true,
      validateInput: v => !/^[A-Za-z0-9_][A-Za-z0-9_.\-]*$/.test(v || '') ? 'Use letters, digits, _, - or . only.'
        : fs.existsSync(path.join(pick[0].fsPath, v)) ? v + ' already exists in that folder.' : null
    });
    if (!name) return;
    const dir = path.join(pick[0].fsPath, name);
    fs.mkdirSync(dir, { recursive: true });
    const mainRel = path.join('src', lib ? 'mod.oms' : 'main.oms');
    const eng = host.resolveEngine(dir);
    let ok = false, detail = '';
    if (eng.found) {
      ok = await new Promise(done => execFile(eng.exe, ['pkg', 'init', name, ...(lib ? ['--lib'] : [])], { cwd: dir, timeout: 15000, windowsHide: true },
        (err, out, errOut) => { detail = (errOut || err && err.message || '').trim(); done(!err && fs.existsSync(path.join(dir, 'omogi.json'))); }));
    }
    if (!ok && !fs.existsSync(path.join(dir, 'omogi.json'))) {   // no engine, or an engine without `pkg init`: same files by hand
      fs.mkdirSync(path.join(dir, 'src'), { recursive: true });
      fs.writeFileSync(path.join(dir, 'omogi.json'), JSON.stringify({ name, version: '0.1.0' }, null, 2) + '\n');
      fs.writeFileSync(path.join(dir, mainRel), lib ? 'function answer() => int {\n    return 42;\n}\n'
        : 'module Console = import "standard/1/Console.oms";\n\nfunction main() => int {\n    Console.println("Hello from ' + name + '");\n    return 0;\n}\n');
      if (lib) fs.writeFileSync(path.join(dir, '.gitignore'), '.omogi/\n.oscache/\nomogi.json.bak\n');
      ok = true;
    } else if (!ok && detail) { vscode.window.showWarningMessage('pkg init said: ' + detail); }
    if (!ok) return;
    await context.globalState.update('omogiscript.openAfterCreate', { dir, file: path.join(dir, mainRel) });
    await vscode.commands.executeCommand('vscode.openFolder', vscode.Uri.file(dir), { forceNewWindow: !!vscode.workspace.workspaceFolders });
  }

  // After the folder opened (the extension restarted with it), show the new file once.
  const pending = context.globalState.get('omogiscript.openAfterCreate');
  if (pending) {
    const ws = workspaceRoot();
    if (ws && path.resolve(ws).toLowerCase() === path.resolve(pending.dir).toLowerCase()) {
      context.globalState.update('omogiscript.openAfterCreate', undefined);
      vscode.workspace.openTextDocument(vscode.Uri.file(pending.file)).then(d => vscode.window.showTextDocument(d), () => {});
    }
  }

  const ask = (prompt, placeHolder) => vscode.window.showInputBox({ prompt, placeHolder, ignoreFocusOut: true });

  const commands = {
    refresh,
    init: async () => {
      const ws = workspaceRoot();
      if (!ws) { vscode.window.showWarningMessage('Open a folder first.'); return; }
      const kind = await vscode.window.showQuickPick([{ label: 'Program', args: [] }, { label: 'Library', args: ['--lib'] }], { placeHolder: 'New project in this folder' });
      if (kind) await pkg(['init', ...kind.args], ws);
    },
    add: async () => {
      const how = await vscode.window.showQuickPick([{ label: 'From GitHub', key: 'github' }, { label: 'From a local folder', key: 'path' }, { label: 'From a .tar.gz URL', key: 'url' }]);
      if (!how) return;
      if (how.key === 'github') {
        const spec = (await ask('GitHub repository', 'user/repo or user/repo@^1.2') || '').trim().replace(/^github:/, '');
        if (spec) await pkg(['add', 'github:' + spec]);
        return;
      }
      let location;
      if (how.key === 'url') location = await ask('Archive URL', 'https://.../package.tar.gz');
      else {
        const pick = await vscode.window.showOpenDialog({ canSelectFiles: false, canSelectFolders: true, openLabel: 'Add this folder' });
        location = pick && pick[0] && path.relative(projectRoot() || '', pick[0].fsPath).replace(/\\/g, '/');
      }
      const alias = location && await ask('Name to import it as', 'letters, digits and _');
      if (alias) await pkg(['add', alias, '--' + how.key, location]);
    },
    remove: async item => {
      if (!item || !item.alias) return;
      const ok = await vscode.window.showWarningMessage(`Remove dependency "${item.alias}"?`, { modal: true }, 'Remove');
      if (ok) await pkg(['remove', item.alias]);
    },
    update: item => pkg(item && item.alias ? ['update', item.alias] : ['update']),
    install: () => pkg(['install']),
    tree: () => pkg(['tree']),
    publish: async () => {
      const bump = await vscode.window.showQuickPick(['patch', 'minor', 'major'], { placeHolder: 'Version bump' });
      if (!bump) return;
      const ok = await vscode.window.showWarningMessage(`Publish a ${bump} release? This commits, tags and pushes with git.`, { modal: true }, 'Publish', 'Dry run');
      if (ok) await pkg(['publish', bump, ...(ok === 'Dry run' ? ['--dry-run'] : [])]);
    }
  };

  const watcher = vscode.workspace.createFileSystemWatcher('**/omogi.json');
  context.subscriptions.push(
    vscode.window.registerTreeDataProvider('omogiscript.packages', provider(packageItems)),
    vscode.window.registerTreeDataProvider('omogiscript.environment', provider(environmentItems)),
    ...Object.entries(commands).map(([k, f]) => vscode.commands.registerCommand('omogiscript.pkg.' + k, f)),
    vscode.commands.registerCommand('omogiscript.newProject', () => createProject(false)),
    vscode.commands.registerCommand('omogiscript.newLibrary', () => createProject(true)),
    watcher, watcher.onDidChange(refresh), watcher.onDidCreate(refresh), watcher.onDidDelete(refresh),
    vscode.window.onDidChangeActiveTextEditor(refresh),
    vscode.workspace.onDidChangeConfiguration(e => { if (e.affectsConfiguration('omogiscript')) refresh(); })
  );
}

module.exports = { activate, parseManifest };