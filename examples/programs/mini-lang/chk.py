import sys
w=open('want.txt').read().split(); g=open(sys.argv[1],errors='replace').read().split('\n')[:-1]
bad=sum(a!=b for a,b in zip(w,g)); print(sys.argv[1],len(g),'of',len(w),'lines,',bad,'mismatches')
if bad or len(g)!=len(w): print(g[:4])
