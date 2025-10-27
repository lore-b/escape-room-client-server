# escape-room-client-server
Gioco testuale “escape room” a 2 giocatori in C su TCP: server con I/O multiplexing (select), client interattivi, protocollo length+payload.

---

# Escape Room TCP in C (2 giocatori)

Gioco testuale “escape room” per **due giocatori** su **TCP**. Un **server** gestisce due **client** in I/O multiplexing con `select()`. Il protocollo applicativo invia un **prefisso binario di lunghezza** seguito da **payload** (stringa NUL-terminata). La documentazione tecnica è in **LaTeX**.

## Funzionalità
- Server TCP su `127.0.0.1:4242` (I/O multiplexing con `select()`).
- Comandi client: `login/signup`, `start <1|2>`, `look`, `take`, `use`, `objs`, `logout`, `end`.
- Enigmi, oggetti, zaino, timer (10 minuti), vittoria con `use tastierino`.

## Requisiti
- GCC / Make (Linux, macOS, WSL o MSYS2).
- (Docs) TeX Live o MiKTeX; su Windows ok con **Strawberry Perl** + `latexmk`.

## Build
```bash
make            # compila server e client
bash scripts/exec2024.sh   # avvia server + 2 client (su Linux/WSL)
```

## Avvio Manuale
```
./server
# digita "start" sul terminale del server quando i client sono collegati
./client 6000
./client 6100
```
