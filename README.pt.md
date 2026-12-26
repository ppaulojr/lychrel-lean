# Projeto Lychrel 196

Estrutura em marcos. Cada resultado positivo é verificado pelo kernel do Lean 4 (só o
core, sem Mathlib); as buscas rodam em C/Python e só servem para *encontrar* o que o Lean
depois prova.

| marco | status | resultado |
|---|---|---|
| 1 | ✔ | 22 (10110₂) é Lychrel em base 2 |
| 2 | ✔ | buscador + gerador de provas; Lychrel provados nas bases 2, 4, 8, 16, 32, 11, 17, 20, 26 |
| 3+ | ✔ | **base 9**: família independente (período 10, blocos crescendo 2 por volta), provada em Lean; a primeira família de base 9 é de Kusayama (out/2026) |
| 3 | ✔ | busca generalizada: base 10 **não tem** famílias autorreprodutoras numa classe ampla (resultado negativo computacional) |
| 4 | em andamento | invariantes regulares: transdutor dobrado ✔, aprendiz SAT ✔ (calibrado na base 2) |
| 5 | ✔ | base 10 sem famílias de blocos de um dígito para períodos 2 a 16, sem limite de pares (`search/back.c`) |
| 6 | ✔ | argumentos além das famílias: cinco agentes e o teste da janela (`arguments/`) — várias rotas fechadas com prova |

---

## Marco 6 — argumentos além das famílias (26/12/2026)

Cinco agentes, cada um num ângulo, com as afirmações principais reconferidas de forma
independente. Detalhes e código em `arguments/` (relatórios em inglês).

**Fechado:**
- **Restos (congruências):** para qualquer semente e qualquer módulo, de cada dois iterados
  seguidos, pelo menos um tem o resto de algum palíndromo do mesmo tamanho (provado).
- **Visões das pontas:** nenhum conjunto decidido pelos 3 níveis de fora é invariante
  (provado); na trajetória do 196, visões até profundidade 27 são refutadas.
- **Janelas locais:** um número de 14.635 dígitos coincide com o 196 nas somas dos 12 pares de
  fora e dos 12 de dentro por 32 passos e vira palíndromo. A janela de dois passos reduz a
  profundidade necessária em só 1,85% dos passos e nunca nos recordes (`arguments/window/`).
- **Invariantes aditivos:** nada novo em 74 classes.
- **Estatística:** o 196 é típico em cerca de 1.200 medidas.
- **"Quase todos":** implicaria a existência de um número de Lychrel na base 10.

**Aberto:** invariantes por autômato (≥ 9 estados já para os 12 primeiros iterados),
universalidade na base 2, famílias da base 10 com blocos de mais de um dígito.

**Identidade:** sem estouro, y − rev(y) = 99·E (E = "vai um" lidos ao contrário); com estouro,
rev(y) = 10y − 99(10E+1), logo o palíndromo é 11(10E+1), só com dígitos 0, 1 e 2.

---

## Marco 4 — invariantes regulares

### Fase 2: o transdutor dobrado (`search/regular.py`)

Um número de L dígitos vira a palavra dos pares espelhados, das pontas para o centro:
(dígito de baixo, dígito de cima) para cada nível, mais um símbolo de meio se L é ímpar.
Inverter-e-somar é então um transdutor finito com estado (vai-um de baixo, vai-um exigido em
cima, transbordamento, dígito que desliza): ele adivinha o vai-um que sobe e confere no nível
seguinte. Validado contra a soma direta em 20.000 números aleatórios de 9 bases: 0 erros, e
cada entrada tem exatamente uma execução aceita (o transdutor é funcional).

### Fase 3: aprendiz SAT de invariantes (`search/learn.py`)

Laço aprendiz/verificador:
- **aprendiz:** menor autômato determinístico que aceita os primeiros iterados da semente,
  rejeita os palíndromos conhecidos e respeita as implicações "aceita w ⇒ aceita step(w)"
  (codificação SAT direta de Heule–Verwer, CaDiCaL, incremental);
- **verificador exato:** busca no produto autômato × transdutor × autômato um w aceito com
  step(w) não aceito, e busca palíndromos aceitos; cada contraexemplo vira restrição.

Se o verificador não acha nada, o autômato é um invariante: todo número aceito — em
particular a semente e todos os seus iterados — é Lychrel.

| alvo | resultado |
|---|---|
| 22 em base 2 | **invariante de 9 estados** em 29 s (47 chamadas SAT); confere em checagem independente (2.000 iterados aceitos, 3.493 números aleatórios aceitos com step aceito e não palíndromo) |
| família regular da base 4 (10 3ⁿ 3323 0ⁿ 00) | **não achou** com até 8 estados em 25 min; o invariante natural dessa família tem 44 estados — o aprendiz atual não escala |

**Verificador aplicado às famílias conhecidas** (`search/family_invariant.py`): para cada
família, o autômato "união das K fases" (o par de blocos vira uma letra repetida) é fechado
pelo transdutor, não aceita palíndromos e aceita o menor membro — confirmado para as **10**
famílias (18 a 4.013 estados), por um método independente do Lean. Teste de mutação
(`mutate_test.py`): 30 de 30 autômatos corrompidos foram rejeitados.

**Conclusão da calibração:** o verificador funciona em escala; o gargalo é o aprendiz. Para
o 196 (fase 4d) ele precisa antes de melhorias — por exemplo, aprender sobre estados abstratos
em vez de letras cruas, ou partir de candidatos estruturados em vez do zero.

---

## Marco 3 — busca generalizada e o caso da base 10

### O que foi generalizado (`search/famdfs2.c`)

| marco 2 | marco 3 |
|---|---|
| blocos só de b−1 e 0 | blocos com **quaisquer dígitos**; cada nível do bloco só precisa ser um *ponto fixo do vai-um* (recebe e repassa o mesmo vai-um nas duas cadeias, a cada passo) |
| um par de blocos | até **4 pares aninhados**: `S0 B1 S1 B2 … SP … B2' S1' B1' S0'` |
| blocos crescem 1 por volta | cada par cresce **δ ∈ 1..4** por volta |
| não-palíndromo automático | não-palíndromo checado passo a passo |
| profundidade limitada | pontas sem limite de profundidade: cada estado é visitado **uma vez** (a subárvore só depende dos vai-uns e dos dígitos que deslizam), o que transforma a busca num grafo finito |
| — | contagem de ramos vivos cortados por limite: **cortes = 0 e sem teto de nós ⇒ a classe foi varrida para números de qualquer tamanho** |

Observação: blocos de *palavras* repetidas que só repassam vai-um não existem — se cada par
espelhado soma b−1, depois de um passo o bloco vira todo 9 ou todo 0. Por isso a
generalização útil é a de dígitos arbitrários com vai-um estável, não a de palavras.

### Base 10

| classe | períodos K varridos por completo | aberto |
|---|---|---|
| 1 par, δ = 1, dígitos quaisquer | 2–16 | — |
| 1 par δ ≤ 4, ou 2 pares δ ≤ 2 (até 8 transbordamentos por volta) | 2–15 | 16 (teto de nós após 29 milhões de estados) |
| até 4 pares, δ ≤ 4 (todos os números de transbordamento possíveis) | 2–15 | 16 (teto de 3·10¹¹ nós e memória cheia com 94 milhões de estados, sem família até ali) |

**Conclusão:** em base 10 não existe número, **de nenhum tamanho**, da forma acima que
volte à própria forma (com os blocos maiores) em até 15 passos. O mecanismo do Seal
— que dá todas as provas conhecidas em outras bases — não funciona em base 10 nessa classe.
(Com a fase 1 do marco 4, o limite subiu para 15 passos na classe mais geral.)

**Onde a base 10 trava: nas pontas.** O par (primeiro dígito, último dígito) evolui como
uma soma de Fibonacci — (T, B) → (T+B+c, T+B mod 10) — e transborda a cada 3–4 passos. Com
2 transbordamentos por volta só K = 4…8 são viáveis, e mesmo nesses a árvore das pontas
morre em poucos níveis ou nunca admite um bloco. O caso mais difícil foi K = 8 com
transbordamento a cada 2 passos: existem cadeias de pontas consistentes de comprimento
arbitrário (como uma expansão 10-ádica), e foi preciso visitar 491 mil estados, com
pontas de até 624 dígitos, para fechar a classe. Em nenhuma delas cabe um bloco.

Isso é coerente com o que se vê na trajetória do 196: o número de blocos cresce junto com
o comprimento, em vez de ficar limitado como numa família autorreprodutora.

### Outras bases (3–36, sem as já conhecidas), classe de até 2 pares, δ ≤ 2, K ≤ 12

Primeira passada (teto 5·10⁸ nós): nenhuma família. Segunda passada nos períodos que tinham
batido no teto (teto 10¹⁰): **família nova em base 9** (abaixo). Situação final:

- varridas por completo em K = 2..12: **3, 5, 7, 13, 15, 19, 21, 22, 23, 25** (e 9, fora o K = 10
  onde está a família);
- ainda abertas (teto de nós): 6 (K = 4, 8, 12), 12 (12), 14 (10), 18 (10, 12), 24 (12),
  27 (12), 28 (8, 12), 29 (8, 12), 30 (10, 12), 31 (12), 33 (12), 34 (12), 35 (12), 36 (12).

Registros em `search/runs3/other.log` e `other2.log`.


### Base 9 — família de Kusayama, verificada em Lean (13/12/2026)

`lean/Lychrel/Families/Kusayama.lean` prova o enunciado de Kusayama na forma dele:
`kusayama (m) (hm : 2 ≤ m) : IsLychrel 9 (ofDigits 9 (Nd m))`, com N(m) = P 8^m 10581 0^m S.
Usa `KusayamaEven` (m = 2t+4) e `KusayamaOdd` (m = 2t+3), geradas por `search/gen_lean.py` a
partir de `search/families_kusayama.txt`; o caso m = 2 sai dos 10 primeiros iterados.
Axiomas padrão; `leanchecker --fresh` ok nos três módulos. Detalhes em
`verification/VERIFICACAO-kusayama.md`.

### Base 9 — família independente (a primeira é de Kusayama, 2026)

A varredura das outras bases com teto maior (fase 1 do marco 4) achou, em base 9, período 10:

    X (8^2n) 8670088242881067 (0^2n) Z      com |X| = |Z| = 396 dígitos

(os dois blocos crescem **2** dígitos por volta — por isso escapou do marco 2, que só testava
crescimento 1, e da primeira varredura do marco 3, que bateu no teto de nós justamente em
base 9, K = 10). `lean/Lychrel/Families/Base9.lean` prova que todo membro é Lychrel e que o
menor deles (812 dígitos em base 9) é Lychrel; só axiomas padrão, `leanchecker --fresh` ok.

**Prioridade:** a existência de Lychrel em base 9 NÃO é nova. Yuki Kusayama publicou outra
família de base 9 (menor membro com 106 dígitos, mesmo mecanismo: período 10, blocos crescendo
2 por volta) em 11/10/2026: "Self-similar reverse-and-add cycles and a base-9 Lychrel family",
Zenodo (https://zenodo.org/records/24581754, https://github.com/dew-web/lychrel-self-similar),
prova assistida por computador, sem assistente de prova. T. B. Hughes publicou famílias em
base 6 formalizadas em Lean (nov/2026, ver MathWorld "Lychrel Number"). O que este projeto
acrescenta: uma família de base 9 diferente, com prova verificada em Lean (e reverificada numa
segunda máquina, ver verification/).

### Controles

- **Regressão:** a busca nova reencontra as famílias do marco 2 (bases 2, 4, 11, 17, 26).
- **Força bruta independente** (`search/brute.c`: todo número X uⁿ Y vⁿ Z pequeno, testado
  por soma direta): em base 4 acha 13 famílias com K = 6 e **todas** estão entre as 51 da busca;
  em base 3 testa 6,6 milhões de candidatos e não acha nenhuma, como a busca; em base 10
  testa 1,09 bilhão (pontas ≤ 2, miolo ≤ 3 dígitos, K ≤ 16) e também não acha nenhuma.
- **Ressalva:** os resultados negativos são computacionais — dependem de o programa de busca
  estar certo e completo, o que foi testado mas não provado formalmente. Os positivos
  continuam verificados pelo Lean.

### Como rodar

```bash
cd search && gcc -O2 -o famdfs2 famdfs2.c && ulimit -s unlimited
./famdfs2 10 8 4 1 100000 200 1 50000000000   # base 10, K=8, 1 par, δ<=4: 0 soluções, cuts=0
./sweep3.sh b10_gen 10 4 4 200 50000000000 2 3 4 5 6 7 8 9 10 11 12 13 14
gcc -O2 -o brute brute.c && ./brute 4 2 5 6     # controle por força bruta
```

---

## Marco 2 — busca automática de famílias e prova gerada

### O formato procurado

    X (u^n) Y (v^n) Z        u + v = b − 1  (um bloco de b−1, outro de 0)

com os dois blocos em posições espelhadas. Na soma com o reverso, cada dígito do bloco
de cima soma com um do bloco de baixo dando b−1, então os blocos **só repassam o
vai-um**. Isso tem duas consequências:

1. dá para construir o número **das pontas para o centro**, par de dígitos por par
   ("nível" p = distância às pontas), chutando os vai-uns que sobem pela metade de cima
   e conferindo um nível mais fundo. Exige-se que, depois de K passos, cada nível volte ao
   seu valor (pontas) ou ao valor do nível anterior (miolo, porque os blocos cresceram
   1). A ramificação esperada por nível é ≈ 1, então a busca é barata;
2. os blocos espelhados u ≠ v garantem sozinhos que **nenhum iterado é palíndromo**.

`search/famdfs.c` faz essa busca em profundidade (porte de `famdfs.py`, que foi
conferido nível a nível contra a soma direta). `search/gen_lean.py` pega uma família,
re-verifica tudo por soma direta e escreve a prova Lean.

### Teste de aceitação

| base | período | família encontrada (n arbitrário) | comparação com a literatura |
|---|---|---|---|
| 2 | 4 | `10 (1ⁿ) 10001 (0ⁿ) 00` | variante da família clássica |
| 4 | 6 | `10 (3ⁿ) 33300000023 (0ⁿ) 00` | família "regular" das potências de 2 |
| 8 | 8 | `10 (7ⁿ) 77700000067 (0ⁿ) 00` | idem |
| 16 | 10 | `10 (Fⁿ) FFF000000EF (0ⁿ) 00` | idem |
| 32 | 12 | `10 (Vⁿ) VVV000000UV (0ⁿ) 00` | idem |
| 11 | 6 | `1246277 (Aⁿ) A170352495681825A5026571A506181864A5143171 (0ⁿ) 0872542` | **idêntica** à do Seal (1996) |
| 17 | 6 | pontas de 29 dígitos, miolo de 32 | mesma órbita das pontas do Seal, miolo **diferente** do publicado |
| 20 | 8 | 472 + 2n dígitos | o Seal só disse que existia (">200 dígitos"); aqui ela está explícita |
| 26 | 4 | `1N5ELA6C (Pⁿ) P6E7 (0ⁿ) 0D59ME5N` | **idêntica** à do Seal |

Tempo de busca: menos de 1 s por base, exceto a 20 (~2 min, período 8, 9,3 bilhões de nós).
As famílias completas estão em `search/families.txt`.

Para cada base, o Lean prova:

```lean
theorem lychrel_family (t : Nat) : IsLychrel b (ofDigits b (P0 t))   -- todo membro, n = 1 + t
theorem lychrel_min : IsLychrel b <número>                          -- o menor membro, explícito
```

Menores membros provados: 11 dígitos (base 2), 17 (bases 4, 8, 16, 32), 22 (base 26),
58 (base 11), 92 (base 17), 474 (base 20).

### Varredura das outras bases (3–36)

Nenhuma família desse formato foi encontrada nas bases 3, 5, 6, 7, 9, 10, 12–15, 18, 19,
21–25, 27–31, 33–36, com períodos 2 a 12, pontas e miolo até 40 níveis cada (até ~160
dígitos explícitos) e teto de 5·10⁸ nós por período. O teto foi atingido só em 6 (K=4),
18 (K=10), 22 (K=10), 29 (K=8), 34 (K=10, 12); nessas a busca **não** foi exaustiva.

**Base 10:** nenhum período bateu no teto, então dentro desses limites a busca foi
exaustiva — não existe família X 9ⁿ Y 0ⁿ Z (ou com os blocos trocados) que volte a si
mesma com n+1 em até 12 passos com pontas ≤ 40 e miolo ≤ ~80 dígitos. Ressalva: a
completude da busca não está provada formalmente; só os achados positivos estão.

### Base de confiança

- Lean 4.36.0, core apenas. `Lychrel/BaseB.lean` define `digits`, `ofDigits`, `rev`,
  `step`, `IsPal`, `iter`, `IsLychrel` para qualquer base (~40 linhas a ler) e prova
  `isPal_iff_step` e `lychrel_iff` (equivalência com a definição da literatura).
- Os 18 teoremas principais (9 bases × família/menor membro) usam só `propext`,
  `Classical.choice`, `Quot.sound`. Sem `sorry`, sem `native_decide`.
- `lake env leanchecker --fresh Lychrel` refaz toda a checagem no kernel (~90 s).

### Como rodar

```bash
cd search
gcc -O2 -o famdfs famdfs.c
./famdfs 11 6 1 10 26 1 1000000000 | python3 family.py   # acha a família da base 11
./sweep.sh out.txt 40 40 500000000 10                    # varredura da base 10, K = 2..12
python3 gen_lean.py families.txt 5 Base11                 # gera lean/Lychrel/Families/Base11.lean
cd ../lean && lake build && lake env lean AuditFamilies.lean
```

---

## Marco 1 — 22 (10110₂) é Lychrel em base 2

Depois de 4 passos (10110 → 100011 → 1010100 → 1101001 → 10110100) a trajetória entra
num ciclo de 4 formas cujos blocos crescem um dígito por volta:

| forma | binário |
|---|---|
| A(n) | `10 1ⁿ 1101 0ⁿ 00` |
| B(n) | `11 0ⁿ 1 000 1ⁿ 01` |
| C(n) | `10 1ⁿ 1101 0ⁿ 000` (= 2·A(n)) |
| D(n) | `11 0ⁿ⁺² 10 1ⁿ⁺¹ 01` → A(n+1) |

Resultado clássico (atribuído a Ronald Sprague; a família foi descrita por David Seal
em 1996). Provado em `lean/Lychrel/TwentyTwo.lean` (`lychrel_22`), com definições em
`Lychrel/Basic.lean`.

## Estrutura

```
lean/Lychrel/Basic.lean        marco 1: definições em base 2
lean/Lychrel/TwentyTwo.lean    marco 1: 22 é Lychrel
lean/Lychrel/BaseB.lean        marco 2: definições e lemas para base b
lean/Lychrel/Families/*.lean   marco 2: provas geradas, uma por base
lean/Audit.lean, AuditFamilies.lean   auditorias (fora da biblioteca)
search/famdfs.c, famdfs.py     busca das pontas para o centro (marco 2)
search/famdfs2.c               busca generalizada com estados visitados uma vez (marco 3)
search/brute.c                 controle por força bruta (marco 3)
search/sweep*.sh, runs3/       varreduras e registros do marco 3
search/regular.py              transdutor dobrado (marco 4, fase 2)
search/learn.py, check_invariant.py   aprendiz SAT e checagem independente (marco 4, fase 3)
search/family_invariant.py, mutate_test.py   invariantes das famílias e teste de mutação
search/families_m3.txt         a família da base 9
search/family.py               montagem e checagem por soma direta
search/gen_lean.py             gerador de provas Lean
search/lyfam.c, lyscan.c       buscas aleatória e por sementes (usadas para comparação)
search/families.txt            as famílias provadas
tools/                         trajetórias e checagens do marco 1
```

## Próximo marco (4): invariantes regulares

Uma família autorreprodutora é o caso mais simples de um *invariante*: um conjunto de números
fechado sob reverse-and-add que não contém palíndromos. Lendo o número "dobrado" (pares de
dígitos espelhados, de fora para dentro), reverse-and-add é um transdutor de estados finitos —
é exatamente a transição de nível usada nas buscas. Então faz sentido procurar invariantes
**regulares**: um autômato pequeno sobre pares de dígitos cujo conjunto seja fechado pelo
transdutor, contenha um iterado do 196 e exclua os palíndromos. Fechamento e exclusão são
decidíveis; a busca do autômato pode ser feita com SAT. O caso da base 2 é um invariante
regular de poucos estados, o que serve de calibração.
