APLICAÇÃO DE DOWNLOAD FTP - Lab 2, Parte 1
Redes de Computadores (RCOM) - FEUP - 2026/2027
==============================================

Autores
-------
- Guilherme Silva
- Tomás Silva


Objetivo
--------

Aplicação em C que descarrega **um único ficheiro** de um servidor FTP. Implementa o
protocolo FTP descrito no **RFC 959** e aceita URLs com a sintaxe do **RFC 1738**:

```
ftp://[<user>:<password>@]<host>[:<port>]/<url-path>
```

Usa duas ligações TCP: a **ligação de controlo** (porta 21), onde circulam os comandos
e as respostas em texto, e a **ligação de dados**, aberta em modo passivo (PASV), por
onde chega o conteúdo do ficheiro.


Compilar e executar
-------------------

```bash
make                     # compila src/*.c para bin/ e gera o executável ./download
./download ftp://ftp.netlab.fe.up.pt/pub/teste.txt
make clean               # apaga bin/ e ./download
```

Sem `make`: `gcc -Wall -Wextra -o download src/*.c`

O ficheiro é guardado na diretoria atual com o mesmo nome que tem no servidor.

Exemplos (servidores de demonstração do Moodle):

```bash
# NetLab, modo anónimo (só dentro do laboratório, com a experiência 6 configurada)
./download ftp://ftp.netlab.fe.up.pt/pub/teste.txt
./download ftp://ftp.netlab.fe.up.pt/pipe.txt

# NetLab, com autenticação rcom:rcom
./download ftp://rcom:rcom@ftp.netlab.fe.up.pt/var/ftp/pub/teste.txt

# Servidores públicos
./download ftp://ftp.up.pt/pub/archlinux/archive/iso/arch-0.8-base-i686.iso
./download ftp://demo:password@test.rebex.net/readme.txt
./download ftp://anonymous:anonymous@ftp.bit.nl/speedtest/100mb.bin
```

Para confirmar que o ficheiro chegou bem, pode comparar-se o tamanho (`ls -l`) com o
anunciado pelo servidor na resposta 150, ou o `md5sum` com o original.


Arquitetura
-----------

O código está em `src/`, dividido por módulos. Cada módulo tem um `.h` com as funções
públicas e um `.c` com a implementação:

```
main.c ──> url.c        (parsing do URL)
       ──> getip.c      (DNS)
       ──> clientTCP.c  (ligação TCP de controlo)
       ──> ftp.c ──> clientTCP.c (ligação TCP de dados)
```

| Módulo | Funções | O que faz |
|---|---|---|
| `src/main.c` | `main`, `fail` | Caso de uso principal: chama os outros módulos pela ordem URL → DNS → controlo → USER/PASS → TYPE I → PASV/RETR → receção → 226 → QUIT. Define os códigos de saída de cada fase. Também grava o ficheiro, lendo a ligação de dados até o servidor a fechar (EOF). |
| `src/url.c/.h` | `parse_url` | Separa utilizador, password, host, porta, caminho e nome do ficheiro (`struct url`). Sem credenciais usa `anonymous` / `anonymous@`. Descodifica `%XX` (por exemplo `%40` = `@`), como pede o RFC 1738. |
| `src/getip.c/.h` | `resolve_host` | Baseado no `getip.c` fornecido: obtém o IP com `gethostbyname()` e guarda-o em `u->ip`. |
| `src/clientTCP.c/.h` | `connect_to` | Baseado no `clientTCP.c` fornecido: recebe IP e porta e devolve o socket ligado. É usada duas vezes, para o controlo e para os dados. |
| `src/ftp.c/.h` | `read_reply`, `send_cmd`, `command`, `parse_pasv`, `pasv_and_retr` | Ligação de controlo: envia comandos terminados em `\r\n` e lê respostas completas, incluindo as **multilinha** (`220-...` até `220 ...`). Do `227 Entering Passive Mode (h1,h2,h3,h4,p1,p2)` calcula o IP e a porta = `p1*256 + p2`. `pasv_and_retr` faz PASV, abre a ligação de dados e envia `RETR`. |


Sequência FTP (caso de uso principal)
-------------------------------------

```
cliente                                         servidor (porta 21)
   | ---- ligação TCP de controlo ---------------> |
   | <--- 220 (boas-vindas, pode ser multilinha) - |
   | ---- USER <user> ----------------------------> |
   | <--- 331 (pede password) -------------------- |
   | ---- PASS <password> ------------------------> |
   | <--- 230 (login feito) ---------------------- |
   | ---- TYPE I (modo binário) ------------------> |
   | <--- 200 ------------------------------------ |
   | ---- PASV -----------------------------------> |
   | <--- 227 (h1,h2,h3,h4,p1,p2) ---------------- |
   | ==== ligação TCP de dados para h1.h2.h3.h4 : p1*256+p2 ====
   | ---- RETR <path> ----------------------------> |
   | <--- 150 (vai começar a transferência) ------ |
   | <=== conteúdo do ficheiro (ligação de dados) = |
   |      o servidor fecha a ligação de dados       |
   | <--- 226 (transferência completa) ----------- |
   | ---- QUIT -----------------------------------> |
   | <--- 221 ------------------------------------ |
```

Notas:
- Se o servidor responder 230 logo ao `USER`, o `PASS` não é enviado.
- A ligação de dados é aberta **antes** do `RETR`, como é habitual em modo passivo.
- O `TYPE I` garante que ficheiros binários (ISO, imagens) chegam sem alterações.
- Se o `RETR` com o caminho relativo der `550` (ficheiro não encontrado), a aplicação
  repete com o caminho absoluto (`/` + caminho). É o que acontece no servidor da NetLab
  com `rcom:rcom`: o utilizador começa na sua *home* e não em `/`, por isso
  `var/ftp/pub/teste.txt` só é encontrado como `/var/ftp/pub/teste.txt`.
- O programa imprime todos os comandos (`>`) e respostas (`<`), o que facilita
  comparar com a captura do Wireshark. A password aparece como `****`.


Tratamento de erros
-------------------

Em caso de erro o programa indica a fase que falhou e termina com um código de saída
diferente para cada fase (`echo $?` mostra-o):

| Código | Fase | Exemplos |
|---|---|---|
| 0 | Sucesso | |
| 1 | Argumentos / URL | Falta o argumento, não começa por `ftp://`, sem caminho, caminho termina em `/` (diretoria) |
| 2 | DNS | Host inexistente ou sem DNS configurado |
| 3 | Ligação de controlo | `connect()` falhou ou o servidor não respondeu 220 |
| 4 | Autenticação | Utilizador ou password errados (530) |
| 5 | `TYPE I` | Resposta diferente de 200 |
| 6 | Modo passivo | `PASV` sem 227, resposta mal formada ou falha na ligação de dados |
| 7 | `RETR` | Ficheiro inexistente ou sem permissões (550) |
| 8 | Transferência | Erro a criar/escrever o ficheiro local, erro de leitura, ou sem 226 no fim |


Testes feitos
-------------

Testado com um servidor FTP local (pyftpdlib), com banner multilinha e com um utilizador
que começa na *home* (como na NetLab):

| Caso | Resultado |
|---|---|
| Anónimo, ficheiro de texto pequeno | OK |
| Anónimo, ficheiro binário de 3 MB | OK, `cmp` igual ao original |
| Com autenticação | OK |
| Credenciais com `@` e `:` codificados (`a%40b:p%3Aw%40x@...`) | OK |
| Caminho absoluto num utilizador com *home* (caso `rcom` da NetLab) | OK, via repetição com `/` |
| Password errada | Código 4 (530) |
| Ficheiro inexistente | Código 7 (550) |
| URL de diretoria / não FTP | Código 1 |
| Host inexistente | Código 2 |

Falta testar no laboratório contra `ftp.netlab.fe.up.pt` (só acessível na rede do I322)
e contra os servidores públicos.


Ficheiros
---------

| Ficheiro | Origem | O que faz |
|---|---|---|
| `src/` | Desenvolvido | Código da aplicação de download (ver Arquitetura). |
| `Makefile` | Desenvolvido | Compila `src/*.c` para `bin/` e gera `./download`. |
| `getip.c` | Fornecido, não alterado | Exemplo original de `gethostbyname()`; base de `src/getip.c`. |
| `clientTCP.c` | Fornecido, não alterado | Exemplo original de cliente TCP; base de `src/clientTCP.c`. |
| `EXP*.md`, `OVERALL.md` | Notas | Apontamentos da Parte 2 (configuração da rede). |
