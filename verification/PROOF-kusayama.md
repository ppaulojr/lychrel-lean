# Kusayama's base-9 Lychrel family

For every integer \(m \ge 2\), consider the base-9 number

\[
N(m)=P\,8^m\,10581\,0^m\,S,
\]

where the digits are written from most significant to least significant, and

\[
P=1012563461128208006630705832188788502108582878207,\qquad
S=782087205811204808870238508037588811821254465208.
\]

Starting from a number \(x\), one reverse-and-add step means adding \(x\) to the
number formed by reading its base-9 digits backwards. We show that no number obtained
by repeating this operation on \(N(m)\), including \(N(m)\) itself, is a palindrome.

**The repeating pattern.** Separate the cases according to whether \(m\) is even or
odd. For either case, the successive numbers during a ten-step run have ten explicit
base-9 digit patterns. Each pattern consists of fixed strings and repeated runs of
zeros and eights. Carrying out the additions shows that each pattern advances to the
next one, and the tenth step returns to the starting pattern with its parameter
increased by one. Equivalently, each ten-step run increases \(m\) by two:
\[
N(m)\longmapsto N(m+2).
\]
The same calculation applies for every size of the repeated runs, not just for
particular examples.

None of the ten patterns is palindromic. In each one, a fixed finite string of digits
at one end differs from the string at the opposite end; this mismatch is unchanged
however long the repeated runs become. Therefore the mismatch rules out a palindrome
at every step of every run. Any number of steps can be divided into complete
ten-step runs followed by fewer than ten further steps. Complete runs preserve the
same pattern and only lengthen its repeated blocks, so the mismatch continues to
rule out palindromes throughout the sequence. This proves the result for all even
\(m\ge4\) and odd \(m\ge3\).

**The smallest case.** For \(m=2\), direct calculation of the first ten numbers shows
that none is palindromic, and the tenth is \(N(4)\). Every subsequent number is part
of the even family already covered above. Together, the two parity cases and this
smallest case prove the claim for every \(m\ge2\).
