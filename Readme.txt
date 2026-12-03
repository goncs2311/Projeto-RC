NetBoX - Redes de Computadores 2026/2027
Instituto Superior Técnico - LEIC Alameda

Grupo: 23
Elementos: 
- Kiara Carvalho ist114215 
- Gonçalo Carrasquinho ist114753

1. DESCRIÇÃO

Aplicação User do projeto NetBoX, desenvolvida em C.
Permite registar utilizadores, publicar e remover recursos,
consultar ficheiros e versões disponíveis e transferir ficheiros
entre peers através de TCP.

2. COMPILAÇÃO

Na pasta principal do projeto, executar:

make

O comando cria o executável "user" na pasta actual.

Para eliminar os ficheiros gerados pela compilação:

make clean

3. EXECUÇÃO

./user -m peerport [-n DSIP] [-p DSport]

Exemplo:

./user -m 58000

Argumentos:
-m: Porta TCP utilizada para receber pedidos de outros peers (obrigatório).
-n: Endereço IPv4 do Directory Server (opcional).
-p: Porta do Directory Server (opcional).

4. COMANDOS

login UID password
logout
unregister
publish filename label
remove filename
list
versions filename
get filename
exit

O comando get consulta automaticamente as versões disponíveis
e tenta descarregar o ficheiro a partir do primeiro peer disponível.

5. TRANSFERÊNCIA DE FICHEIROS

Os ficheiros publicados devem estar na directoria de execução
da aplicação.

Os ficheiros recebidos são guardados nessa mesma directoria.

6. REQUISITOS

Sistema Linux com suporte para sockets POSIX.
Compilador GCC e ferramenta make.

## 7. UTILIZADORES E FICHEIROS DE TESTE

Foram utilizados os seguintes utilizadores para testar a aplicação NetBoX:

| UID | Password de teste | Ficheiros publicados |
|---|---|---|
| 114215 | abcdefgh | [housewife.txt] |
| 676769 | abcdefgh | [bubble.txt] |

Os ficheiros publicados estão associados aos respectivos utilizadores no Directory Server (DS).

Para realizar uma transferência entre dois peers:

1. Iniciar duas instâncias da aplicação, utilizando portas TCP diferentes.
2. Efectuar login com um utilizador diferente em cada instância.
3. Garantir que o ficheiro pretendido existe na directoria de execução do peer que o publicou.
4. No segundo peer, executar `get filename`.

O comando `get` consulta automaticamente as versões existentes e selecciona o primeiro peer disponível (AVL).