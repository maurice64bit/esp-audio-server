const WebSocket = require('ws');
const http = require('http');
const fs = require('fs');
const path = require('path');

// 1. Create a base HTTP server to satisfy cloud health checks and serve the web UI
const server = http.createServer((req, res) => {
    if (req.method === 'GET' && req.url === '/') {
        const filePath = path.join(__dirname, 'index.html');
        fs.readFile(filePath, (err, data) => {
            if (err) {
                res.writeHead(500, { 'Content-Type': 'text/plain' });
                res.end('Server error');
                return;
            }
            res.writeHead(200, { 'Content-Type': 'text/html' });
            res.end(data);
        });
        return;
    }

    res.writeHead(200, { 'Content-Type': 'text/plain' });
    res.end('Audio Streamer Cloud Server is Online\n');
});

// 2. Initialize WebSocket systems
const wssESP = new WebSocket.Server({ noServer: true });
const wssClient = new WebSocket.Server({ noServer: true });
let connectedClients = new Set();

// 3. Handle data coming from the ESP32
wssESP.on('connection', (ws, req) => {
    const pathname = new URL(req.url || '/', 'http://localhost').pathname;

    if (pathname !== '/stream' && pathname !== '/esp32') {
        ws.close();
        return;
    }

    console.log('ESP32 Microphone Connected!');
    
    ws.on('message', (data) => {
        // Broadcast the raw audio bytes instantly to all listening browsers
        connectedClients.forEach(client => {
            if (client !== ws && client.readyState === WebSocket.OPEN) {
                client.send(data);
            }
        });
    });

    ws.on('close', () => console.log('ESP32 disconnected.'));
});

// 4. Handle incoming browser listening clients
wssClient.on('connection', (ws) => {
    console.log('A browser client has started listening!');
    connectedClients.add(ws);
    
    ws.on('close', () => {
        console.log('Browser client stopped listening.');
        connectedClients.delete(ws);
    });
});

// 5. Route network traffic based on the URL paths
server.on('upgrade', (request, socket, head) => {
    const pathname = new URL(request.url || '/', 'http://localhost').pathname;
    
    if (pathname === '/stream' || pathname === '/esp32') {
        wssESP.handleUpgrade(request, socket, head, (ws) => {
            wssESP.emit('connection', ws, request);
        });
    } else if (pathname === '/listen') {
        wssClient.handleUpgrade(request, socket, head, (ws) => {
            wssClient.emit('connection', ws, request);
        });
    } else {
        socket.destroy(); // Reject unknown connections
    }
});

// 6. Bind to the dynamic port required by Render
const PORT = process.env.PORT || 3000;
server.listen(PORT, () => console.log(`Server running on port ${PORT}`));

