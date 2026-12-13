# Verificação — família de Kusayama na base 9 (13/12/2026)

Enunciado verificado (Lean 4.36.0, só o núcleo, sem Mathlib):

    theorem Lychrel.Families.Kusayama.kusayama (m : Nat) (hm : 2 ≤ m) :
        IsLychrel 9 (ofDigits 9 (Nd m))

onde Nd m são os dígitos (do menos significativo para o mais) de
N(m) = P 8^m 10581 0^m S, com
P = 1012563461128208006630705832188788502108582878207 e
S = 782087205811204808870238508037588811821254465208.

Fonte: Yuki Kusayama, Zenodo 24581754 (primeira versão 11/10/2026).

Como a prova é montada
- KusayamaEven.lean: m = 2t+4, gerado por search/gen_lean.py a partir de search/families_kusayama.txt (linha 1).
- KusayamaOdd.lean: m = 2t+3, idem (linha 2).
- Kusayama.lean: gerado por search/gen_kusayama.py; liga as duas famílias à parametrização N(m) e trata m = 2 calculando os 10 primeiros iterados (nenhum é palíndromo; o 10º é N(4)).
- Teorema numérico: lychrel_N2 (N(2) tem 106 dígitos na base 9 e 101 em decimal).

Resultados
- lake build do projeto inteiro: ok.
- #print axioms (AuditFamilies.lean, 26 teoremas): todos dependem só de [propext, Classical.choice, Quot.sound]; nenhum sorryAx (audit.log).
- leanchecker --fresh, um módulo por vez: KusayamaEven ok (82 s), KusayamaOdd ok (84 s), Kusayama ok (95 s).
- Checagem independente em Python: N(m) → N(m+2) em 10 passos, sem palíndromos, para m = 2..40.

SHA-256
d593dff1021f2fb52e3776addfaed387867bf8c313b2942610e5b530d6a236a3  lean/Lychrel/Families/Kusayama.lean
5849db7b4b236280bce2184c594576d46674fb8c14c11d59ddf97d26385f2fb0  lean/Lychrel/Families/KusayamaEven.lean
907a4050baaa7bb42e1f6a05c9eb105d551846025d290533cb2fe26943436abf  lean/Lychrel/Families/KusayamaOdd.lean
824f0ea58207e43882a96fc6b16e677506ab3c6a7ee9a78e80df9f8e10bbe066  lean/Lychrel/BaseB.lean
