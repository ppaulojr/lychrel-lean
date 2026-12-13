# Verificação da família da base 9 — 2026-12-13

Máquina: MacBook Pro Intel de Pedro Paulo (macbook-pro-de-pedro-local), numa VM Linux
Linux 6.8.0-149-generic, 4 núcleos, 4 GB. Fontes: lychrel-base9.zip, descompactado em ~/git/lychrel.

Toolchain: Lean (version 4.36.0, x86_64-unknown-linux-gnu, commit 611c117bfaf7b7ae1cfcf246ce6fba31e8f509e9, Release), baixado da release oficial no GitHub.
Sem Mathlib.

| Checagem | Resultado |
|---|---|
| lake build (projeto inteiro, 10 bases) | ok, 65 s |
| #print axioms dos 20 teoremas principais | todos: [propext, Classical.choice, Quot.sound]; nenhum sorryAx |
| leanchecker --fresh Lychrel.Families.Base9 | ok (exit 0), 104 s |
| Ciclo de 10 passos por soma direta em Python puro (n = 1, 2, 3, 10, 50) | ok |

SHA-256 dos arquivos verificados:
824f0ea58207e43882a96fc6b16e677506ab3c6a7ee9a78e80df9f8e10bbe066  Lychrel/BaseB.lean
66afa8e49451580e9ba103076df84d4961e79a90c59aaee508a73c8fff9cc59a  Lychrel/Families/Base9.lean

Logs: build.log, audit.log, checker9.log nesta pasta.
