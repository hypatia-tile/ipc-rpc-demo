# ipc-rpc-demo

Simple demonstration of "Calc+KV" microservice using local RPC.

## Operations (opcodes):

Start with 4 procedures:

1. `ADD(a, b) -> sum`
2. `MUL(a, b) -> product`
3. `PUT(key, value) -> OK/ERR`
4. `GET(key) -> value/ERR`

These procedures are classified into two categories:

* RPC for stateless procedures (ADD/MUL)
* RPC for stateful procedures (PUT/GET)

## Semantics (very explicit)

Under the current model:

* 1 connection = 1 request = 1 response
* client blocks
* server handles one request, responds, closes
* server can be sequential (no concurrency yet)

That's clean, debuggable, and teaches the right things.

