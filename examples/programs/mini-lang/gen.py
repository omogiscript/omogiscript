import random
random.seed(1)
def expr(d,vars):
    if d>3 or random.random()<.3:
        return random.choice(vars) if vars and random.random()<.5 else str(random.randint(0,20))
    r=random.random()
    if r<.1: return "-"+expr(d+1,vars) if True else ""
    op=random.choice(["+","-","*","<","<=",">","==","!=","&&","||"])
    return f"({expr(d+1,vars)} {op} {expr(d+1,vars)})"
def py(s,env):
    s=s.replace("&&"," and ").replace("||"," or ")
    return s
import ast
def ev(n,env):
    if isinstance(n,ast.Constant): return n.value
    if isinstance(n,ast.Name): return env[n.id]
    if isinstance(n,ast.UnaryOp): return -ev(n.operand,env)
    if isinstance(n,ast.BoolOp):
        v=ev(n.values[0],env)
        for x in n.values[1:]:
            if isinstance(n.op,ast.Or):
                if v: return 1
            elif not v: return 0
            v=ev(x,env)
        return v
    o=n.ops[0] if isinstance(n,ast.Compare) else n.op
    a=ev(n.left,env); b=ev(n.comparators[0] if isinstance(n,ast.Compare) else n.right,env)
    import operator as O
    f={ast.Add:O.add,ast.Sub:O.sub,ast.Mult:O.mul,ast.Lt:O.lt,ast.LtE:O.le,ast.Gt:O.gt,ast.Eq:O.eq,ast.NotEq:O.ne}[type(o)]
    return int(f(a,b))
cases=[]
for i in range(400):
    env={};src=""
    for v in "abc":
        e=expr(1,list(env)); env[v]=ev(ast.parse(py(e,env),mode="eval").body,env); src+=f"let {v} = {e}; "
    e=expr(0,list(env)); src+=f"print {e};"
    cases.append((src,ev(ast.parse(py(e,env),mode="eval").body,env)))
open("cases.txt","w").write("\n".join(s for s,_ in cases)+"\n")
open("want.txt","w").write("\n".join(str(w) for _,w in cases)+"\n")
