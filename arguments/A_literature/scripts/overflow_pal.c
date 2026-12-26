/* For x <= N: when F(x)=x+rev(x) is a palindrome WITH overflow (length grows),
   test the p196.org "Kruppa" condition: every outer pair sum s_i in {0,11},
   and (odd length) middle digit 0. Count violations; print first few. */
#include <stdio.h>
#include <stdlib.h>
static int digs(unsigned long long x, int *d){int n=0; while(x){d[n++]=x%10; x/=10;} return n;}
static int ispal(int *d,int n){for(int i=0;i<n/2;i++) if(d[i]!=d[n-1-i]) return 0; return 1;}
int main(int argc,char**argv){
  unsigned long long N = argc>1? strtoull(argv[1],0,10):10000000ULL;
  long nov=0, ok=0, bad=0; int a[24], y[24];
  for(unsigned long long x=1;x<=N;x++){
    int n=digs(x,a); unsigned long long r=0; for(int i=0;i<n;i++) r=r*10+a[i];
    unsigned long long s=x+r; int m=digs(s,y);
    if(m==n+1 && ispal(y,m)){
      nov++; int good=1;
      for(int i=0;i<n/2;i++){int t=a[i]+a[n-1-i]; if(t!=0 && t!=11) good=0;}
      if(n%2==1 && a[n/2]!=0) good=0;
      if(good) ok++; else { bad++; if(bad<=10) printf("violation: x=%llu F(x)=%llu\n",x,s); }
    }
  }
  printf("N=%llu overflow palindromes=%ld satisfy {0,11}+centre0: %ld violate: %ld\n",N,nov,ok,bad);
  return 0;
}
