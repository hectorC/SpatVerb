"""Pick a reproducible 48 kHz starting grid by penalizing clustered two-hop arrivals."""
from collections import Counter
from math import gcd
import random
def generate(n,seed=None):
    rng=random.Random(seed)
    lengths=[]
    sums=Counter()
    for i in range(n):
        target=round(912+2592*i/(n-1))
        radius=round(1040/(n-1)) if i and seed is not None else 0
        choices=[]
        for candidate in range(target-radius,target+radius+1):
            if all(gcd(candidate,x)==1 for x in lengths): choices.append(candidate)
        if not choices:
            x=target+radius+1
            while not all(gcd(x,t)==1 for t in lengths): x+=1
            choices=[x]
        def score(t):
            return sum(5*sums[t+x]+sums[t+x-1]+sums[t+x+1] for x in lengths)+rng.random()
        val=min(choices,key=score)
        lengths.append(val)
        sums.update(val+x for x in lengths)
    return sum(x*x for x in sums.values()),max(sums.values()),len(sums),lengths
if __name__=='__main__':
    for n in [32,64]:
        print(n,generate(n))
        print(n,min(generate(n,i) for i in range(12)))
