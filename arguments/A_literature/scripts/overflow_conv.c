/* Converse: x <= N with every outer pair sum in {0,11} and (odd n) middle digit 0
   => is F(x) an overflow palindrome? */
#include <stdio.h>
#include <stdlib.h>
static int digs(unsigned long long x, int *d){int n=0; while(x){d[n++]=x%10; x/=10;} return n;}
static int ispal(int *d,int n){for(int i=0;i<n/2;i++) if(d[i]!=d[n-1-i]) return 0; return 1;}
int main(int argc,char**argv){
  unsigned long long N = argc>1? strtoull(argv[1],0,10):10000000ULL;
  long cand=0, yes=0; int a[24], y[24];
  for(unsigned long long x=1;x<=N;x++){
    int n=digs(x,a), good=1;
    for(int i=0;i<n/2;i++){int t=a[i]+a[n-1-i]; if(t!=0 && t!=11){good=0;break;}}
    if(n%2==1 && a[n/2]!=0) good=0;
    if(n==1) good=0;
    if(!good) continue;
    cand++;
    unsigned long long r=0; for(int i=0;i<n;i++) r=r*10+a[i];
    unsigned long long s=x+r; int m=digs(s,y);
    if(m==n+1 && ispal(y,m)) yes++; else if(cand-yes<=5) printf("counterexample x=%llu F=%llu\n",x,s);
  }
  printf("N=%llu candidates=%ld overflow-palindromic=%ld\n",N,cand,yes);
  return 0;
}
