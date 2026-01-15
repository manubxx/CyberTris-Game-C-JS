// bridge.js
const WebSocket = require('ws');
const net = require('net');
const http = require('http'); // Modulo per il server web
const fs = require('fs');     // Modulo per leggere i file
const path = require('path');

const WEB_PORT = 8080;
const C_SERVER_PORT = 12345;
const C_SERVER_HOST = process.env.SERVER_HOST || '127.0.0.1';

// 1. Creiamo un Server HTTP classico per servire la pagina HTML
const server = http.createServer((req, res) => {
    // Se la richiesta è per la root o index.html
    if (req.method === 'GET' && (req.url === '/' || req.url === '/index.html')) {
        const filePath = path.join(__dirname, 'index.html');
        
        fs.readFile(filePath, (err, data) => {
            if (err) {
                res.writeHead(500);
                res.end('Errore: index.html non trovato nel container.');
                return;
            }
            res.writeHead(200, { 'Content-Type': 'text/html' });
            res.end(data);
        });
    } else {
        res.writeHead(404);
        res.end('Not Found');
    }
});

// 2. Colleghiamo il WebSocket Server allo stesso server HTTP
// In questo modo condividono la porta 8080
const wss = new WebSocket.Server({ server });

console.log(`Server Web + WebSocket avviato sulla porta ${WEB_PORT}`);

wss.on('connection', function connection(ws) {
    console.log('Nuovo client web connesso via WebSocket!');

    const tcpClient = new net.Socket();
    
    // Gestione errori connessione C
    tcpClient.on('error', (err) => {
        console.error("Errore connessione al Server C:", err.message);
        ws.send("LOSE Errore connessione Server C\n");
    });

    tcpClient.connect(C_SERVER_PORT, C_SERVER_HOST, function() {
        console.log('Ponte stabilito con il Server C');
    });

    ws.on('message', function incoming(message) {
        tcpClient.write(message.toString() + "\n");
    });

    tcpClient.on('data', function(data) {
        ws.send(data.toString());
    });

    ws.on('close', () => tcpClient.end());
    tcpClient.on('close', () => ws.close());
});

// 3. Avviamo il server completo
server.listen(WEB_PORT, () => {
    console.log(`Gioco raggiungibile su http://localhost:${WEB_PORT}`);
});