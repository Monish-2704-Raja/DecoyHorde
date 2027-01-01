import unreal, os, sys, time
S="/private/tmp/claude-501/s/084649044005/scratchpad"
import __main__
_n=os.environ.get("DH_OUT","out"); _f=open(f"{S}/{_n}.out","w")
def p(*a): _f.write(" ".join(str(x) for x in a)+"\n"); _f.flush()
