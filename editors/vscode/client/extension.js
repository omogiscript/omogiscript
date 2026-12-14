// client/extension.js
const path = require('path');
const { LanguageClient, TransportKind } = require('vscode-languageclient/node');

let client;

function activate(context) {
  const serverModule = path.join(__dirname, '..', 'server', 'server.js');
  const serverOptions = {
    run: { module: serverModule, transport: TransportKind.ipc },
    debug: { module: serverModule, transport: TransportKind.ipc, options: { execArgv: ['--nolazy', '--inspect=6009'] } }
  };
  const clientOptions = {
    documentSelector: [{ scheme: 'file', language: 'omogiscript' }],
    synchronize: { configurationSection: 'omogiscript' }
  };

  client = new LanguageClient('omogiLangServer', 'OmogiScript Language Server', serverOptions, clientOptions);
  client.start();
  context.subscriptions.push({ dispose: () => client && client.stop() });
}

function deactivate() {
  return client ? client.stop() : undefined;
}

module.exports = { activate, deactivate };