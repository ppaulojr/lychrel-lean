/* For every x <= 10^7: if F(x) overflows and is a palindrome, check (i) all digits of F(x) are <= 2,
   (ii) F(x) = 11*(10E+1) with E = sum_i c_{n-1-i} 10^i (reversed carry string).  Also checks, for all x,
   the identities  F(x) - rev(F(x)) = 99E (no overflow)  and  rev(F(x)) = 10F(x) - 99(10E+1) (overflow). */
#include <stdio.h>
int main(void){ long cnt=0, bad=0, idbad=0;
 for(long x=1;x<=10000000;x++){ int a[24],y[25],c[25],n=0; long t=x; while(t){a[n++]=t%10;t/=10;}
  int cc=0; for(int i=0;i<n;i++){c[i]=cc; int s=a[i]+a[n-1-i]+cc; y[i]=s%10; cc=s/10;} int m=n; if(cc) y[m++]=1;
  long Fx=0,rF=0,E=0; for(int i=m-1;i>=0;i--) Fx=Fx*10+y[i]; for(int i=0;i<m;i++) rF=rF*10+y[i]; for(int i=0;i<n;i++) E=E*10+c[i];
  if(!cc){ if(Fx-rF!=99*E) idbad++; } else { if(rF!=10*Fx-99*(10*E+1)) idbad++; }
  if(cc && Fx==rF){ cnt++; int ok=1; for(int i=0;i<m;i++) if(y[i]>2) ok=0; if(Fx!=11*(10*E+1)) ok=0; if(!ok) bad++; } }
 printf("overflow palindromes F(x), x<=1e7: %ld; violating (digit>2 or F(x)!=11(10E+1)): %ld; identity failures: %ld\n",cnt,bad,idbad); }
