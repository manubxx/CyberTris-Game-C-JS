# 🕹️ CYBERTRIS // Cyberpunk Multiplayer System

**CYBERTRIS** è un'implementazione distribuita del gioco del Tris (Tic-Tac-Toe) caratterizzata da un'architettura ibrida Client-Server e un'interfaccia grafica 3D immersiva in stile Cyberpunk.

Il progetto dimostra l'integrazione tra programmazione di sistema (C/Socket), tecnologie web moderne (Node.js/WebSocket) e rendering grafico (Three.js), il tutto orchestrato tramite Docker.

---

## 🚀 Requisiti

Per avviare il progetto nel modo più semplice e veloce, è necessario avere installato:

* **Docker**
* **Docker Compose**

Non è richiesta l'installazione locale di compilatori C o Node.js se si utilizza Docker.

---

## 🛠️ Istruzioni per l'Esecuzione (Docker)

Il progetto è "Docker-Ready". Segui questi passaggi per avviare l'intero sistema:

1.  **Apri il terminale** nella cartella radice del progetto (dove si trova il file `docker-compose.yml`).

2.  **Costruisci e avvia i container** con il comando:
    ```bash
    docker compose up --build
    ```

3.  Attendi che nel terminale appaiano i messaggi di avvio:
    * Server C: `Server running on port 12345...`
    * Bridge Node: `Ponte WebSocket avviato sulla porta 8080`

4.  **Accedi al Gioco:**
    Apri il tuo browser preferito (Chrome, Firefox, Edge) e visita:
    👉 **http://localhost:8080**

5.  **Multiplayer:**
    Per testare il gioco, apri **due o più schede** del browser (o finestre diverse) allo stesso indirizzo. Ogni scheda rappresenta un giocatore diverso.

---

## ⚙️ Architettura del Sistema

Il sistema è composto da tre moduli principali che comunicano tra loro:

### 1. Game Server (Backend C)
* **Ruolo:** Gestisce la logica del gioco, lo stato delle partite, la memoria condivisa e la sincronizzazione.
* **Tecnologia:** C Puro, POSIX Threads, TCP Sockets.
* **Dettagli:** Utilizza un thread per ogni client connesso e Mutex per proteggere l'accesso concorrente ai dati delle partite.

### 2. Communication Bridge (Middleware)
* **Ruolo:** Agisce da intermediario per tradurre i protocolli.
* **Tecnologia:** Node.js.
* **Funzionamento:** Converte i messaggi **WebSocket** (provenienti dal browser) in pacchetti **TCP Raw** (per il server C) e viceversa.

### 3. Client Grafico (Frontend)
* **Ruolo:** Interfaccia utente per il giocatore.
* **Tecnologia:** HTML5, CSS3, JavaScript, Three.js.
* **Features:** Rendering 3D della scacchiera, effetti Post-Processing (Bloom), gestione asincrona degli eventi di rete.

---

## 🎮 Guida all'Uso

### Nella Lobby
* **Operatore:** Inserisci il tuo nickname in alto a sinistra e premi **LINK**.
* **Nuova Partita:** Clicca su **[+] NUOVA MATRICE** per creare una stanza. La partita apparirà nella lista "TUOI SISTEMI" e nella "RETE GLOBALE" degli altri giocatori.
* **Unisciti:** Se vedi una partita nella "RETE GLOBALE", clicca su **LINK** per inviare una richiesta di sfida.
* **Guida:** Clicca sul pulsante **[ ? ] MANUAL** in alto a destra per consultare la documentazione tecnica in-game.

### Durante il Gioco
1.  Il creatore della partita riceverà una notifica di sfida: deve premere **ACCETTA** per iniziare.
2.  La partita inizia. Il giocatore **X** (Rosso) muove per primo.
3.  Clicca sui cilindri della scacchiera 3D per fare la tua mossa.
4.  **Vittoria/Sconfitta:**
    * Il vincitore può richiedere la **RIVINCITA** (tasto verde).
    * Lo sconfitto deve tornare alla lobby (tasto rosso) e attendere che il vincitore crei la rivincita.

---

## 🧪 Esecuzione Manuale (Senza Docker)

*Opzionale: Solo se si desidera compilare manualmente i componenti.*

**1. Avviare il Server C:**
```bash
gcc server.c game.c -o server -pthread
./server 12345

**1. Avviare il Bridge Node.js:**
cd client
npm install
node Bridge.js
