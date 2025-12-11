import React, { useState, useEffect, useRef } from 'react';
import { AlertCircle, Thermometer, Droplets, Radio, MapPin, Bell, Users, Lightbulb, Wifi, WifiOff } from 'lucide-react';

const SmartMiningHelmet = () => {
  const [miners, setMiners] = useState([]);
  const [selectedMiner, setSelectedMiner] = useState(null);
  const [alerts, setAlerts] = useState([]);
  const [connectionStatus, setConnectionStatus] = useState('disconnected');
  const wsRef = useRef(null);
  const prevMinersRef = useRef({});

  // WebSocket connection to backend server
  useEffect(() => {
    const connectWebSocket = () => {
      const ws = new WebSocket('ws://localhost:3001');
      wsRef.current = ws;

      ws.onopen = () => {
        console.log('✓ Connected to helmet data server');
        setConnectionStatus('connected');
      };

      ws.onmessage = (event) => {
        try {
          const data = JSON.parse(event.data);
          
          if (data.type === 'helmetUpdate' && data.miners) {
            // Check for alerts on data changes
            data.miners.forEach((miner: { id: string | number; objDetected: any; name: any; temp: number; motion: any; humidity: number; }) => {
              const prevMiner = prevMinersRef.current[miner.id];
              
              if (prevMiner) {
                // Falling object alert
                if (miner.objDetected && !prevMiner.objDetected) {
                  addAlert(`FALLING OBJECT detected near ${miner.name}!`, "danger");
                }
                // Critical temperature
                if (miner.temp > 38 && prevMiner.temp <= 38) {
                  addAlert(`CRITICAL temperature for ${miner.name}: ${miner.temp.toFixed(1)}°C`, "danger");
                }
                // No motion warning
                if (!miner.motion && prevMiner.motion) {
                  addAlert(`No motion detected for ${miner.name}`, "warning");
                }
                // Temperature warning
                if (miner.temp > 35 && miner.temp <= 38 && prevMiner.temp <= 35) {
                  addAlert(`Temperature warning for ${miner.name}: ${miner.temp.toFixed(1)}°C`, "warning");
                }
                // Humidity warning
                if (miner.humidity > 80 && prevMiner.humidity <= 80) {
                  addAlert(`High humidity for ${miner.name}: ${miner.humidity.toFixed(1)}%`, "warning");
                }
              }
              
              prevMinersRef.current[miner.id] = { ...miner };
            });

            setMiners(data.miners);
            
            // Update selected miner if it exists in new data
            if (selectedMiner) {
              const updatedSelected = data.miners.find((m: { id: any; }) => m.id === selectedMiner.id);
              if (updatedSelected) {
                setSelectedMiner(updatedSelected);
              }
            } else if (data.miners.length > 0) {
              // Auto-select first miner if none selected
              setSelectedMiner(data.miners[0]);
            }
          }
        } catch (err) {
          console.error('Error parsing WebSocket message:', err);
        }
      };

      ws.onerror = (error) => {
        console.error('WebSocket error:', error);
        setConnectionStatus('error');
      };

      ws.onclose = () => {
        console.log('WebSocket connection closed. Reconnecting...');
        setConnectionStatus('disconnected');
        // Attempt to reconnect after 3 seconds
        setTimeout(connectWebSocket, 3000);
      };
    };

    connectWebSocket();

    // Cleanup on unmount
    return () => {
      if (wsRef.current) {
        wsRef.current.close();
      }
    };
  }, []);

  const addAlert = (message: string, type: string) => {
    const newAlert = { id: Date.now(), message, type, time: new Date().toLocaleTimeString() };
    setAlerts((prev: any) => [newAlert, ...prev].slice(0, 10));
  };

  const getStatusColor = (status: any) => {
    switch(status) {
      case "danger": return "bg-red-500";
      case "warning": return "bg-yellow-500";
      default: return "bg-green-500";
    }
  };

  const getLEDColor = (status: any) => {
    switch(status) {
      case "danger": return "#ef4444";
      case "warning": return "#eab308";
      default: return "#22c55e";
    }
  };

  // Send command to helmet via WebSocket
  const sendCommand = (helmetId: number, command: string) => {
    if (wsRef.current && wsRef.current.readyState === WebSocket.OPEN) {
      wsRef.current.send(JSON.stringify({
        type: 'command',
        helmetId,
        command
      }));
      console.log(`Sent command to Helmet ${helmetId}: ${command}`);
    }
  };

  return (
    <div className="min-h-screen bg-gray-900 text-white p-6">
      <div className="max-w-7xl mx-auto">
        <header className="mb-6">
          <div className="flex items-center justify-between">
            <div className="flex items-center gap-3">
              <div className="w-12 h-12 bg-yellow-600 rounded-lg flex items-center justify-center">
                ⛑️
              </div>
              <div>
                <h1 className="text-3xl font-bold flex items-center gap-3">
                  Smart Mining Helmet - Surface Dashboard
                </h1>
                <p className="text-gray-400">Real-time underground monitoring system via LoRa</p>
              </div>
            </div>
            
            {/* Connection Status */}
            <div className={`flex items-center gap-2 px-4 py-2 rounded-lg ${
              connectionStatus === 'connected' ? 'bg-green-900/30 border border-green-500' :
              connectionStatus === 'error' ? 'bg-red-900/30 border border-red-500' :
              'bg-gray-700 border border-gray-600'
            }`}>
              {connectionStatus === 'connected' ? (
                <>
                  <Wifi className="w-5 h-5 text-green-400" />
                  <span className="text-green-400 font-medium">Live</span>
                </>
              ) : (
                <>
                  <WifiOff className="w-5 h-5 text-gray-400" />
                  <span className="text-gray-400">Connecting...</span>
                </>
              )}
              {miners.length > 0 && (
                <span className="ml-2 text-sm text-gray-400">
                  {miners.length} helmet{miners.length !== 1 ? 's' : ''} online
                </span>
              )}
            </div>
          </div>
        </header>

        <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
          {/* Mine Map */}
          <div className="lg:col-span-2 bg-gray-800 rounded-lg p-6">
            <h2 className="text-xl font-bold mb-4 flex items-center gap-2">
              <MapPin className="w-5 h-5" />
              Underground Location Tracking
            </h2>
            <div className="relative bg-gray-700 rounded-lg h-96 border-2 border-gray-600">
              <div className="absolute top-2 left-2 text-xs text-gray-400">Tunnel Network</div>
              
              {/* Tunnel paths */}
              <svg className="absolute inset-0 w-full h-full">
                <line x1="50" y1="200" x2="550" y2="200" stroke="#4b5563" strokeWidth="40" />
                <line x1="300" y1="50" x2="300" y2="350" stroke="#4b5563" strokeWidth="40" />
              </svg>

              {/* Miners */}
              {miners.map((miner: { id: any; status: any; x: any; y: any; objDetected: any; }) => (
                <div
                  key={miner.id}
                  className={`absolute w-12 h-12 rounded-full ${getStatusColor(miner.status)} flex items-center justify-center cursor-pointer transform -translate-x-6 -translate-y-6 shadow-lg transition-all hover:scale-110`}
                  style={{ left: miner.x, top: miner.y }}
                  onClick={() => setSelectedMiner(miner)}
                >
                  <Users className="w-6 h-6" />
                  {miner.objDetected && (
                    <div className="absolute -top-8 left-1/2 transform -translate-x-1/2 animate-pulse">
                      <AlertCircle className="w-6 h-6 text-red-500" />
                    </div>
                  )}
                </div>
              ))}
            </div>

            {/* Legend */}
            <div className="flex gap-6 mt-4 text-sm">
              <div className="flex items-center gap-2">
                <div className="w-4 h-4 bg-green-500 rounded-full"></div>
                <span>Safe</span>
              </div>
              <div className="flex items-center gap-2">
                <div className="w-4 h-4 bg-yellow-500 rounded-full"></div>
                <span>Warning</span>
              </div>
              <div className="flex items-center gap-2">
                <div className="w-4 h-4 bg-red-500 rounded-full"></div>
                <span>Danger</span>
              </div>
            </div>
          </div>

          {/* Miner Details */}
          <div className="bg-gray-800 rounded-lg p-6">
            <h2 className="text-xl font-bold mb-4">Miner Details</h2>
            {selectedMiner ? (
              <div className="space-y-4">
                <div className="bg-gray-700 rounded-lg p-4">
                  <div className="flex items-center justify-between mb-3">
                    <h3 className="text-lg font-bold">{selectedMiner.name}</h3>
                    <div className={`w-3 h-3 rounded-full ${getStatusColor(selectedMiner.status)} animate-pulse`}></div>
                  </div>

                {/* LED Strip Indicator */}
                <div className="mb-4">
                  <div className="text-sm text-gray-400 mb-2 flex items-center gap-2">
                    <Lightbulb className="w-4 h-4" />
                    Helmet LED Status
                  </div>
                  <div className="flex gap-2 h-8 rounded overflow-hidden">
                    <div className="flex-1" style={{ backgroundColor: getLEDColor(selectedMiner.status) }}></div>
                    <div className="flex-1" style={{ backgroundColor: getLEDColor(selectedMiner.status) }}></div>
                    <div className="flex-1" style={{ backgroundColor: getLEDColor(selectedMiner.status) }}></div>
                  </div>
                </div>

                <div className="space-y-3">
                  <div className="flex items-center justify-between">
                    <span className="flex items-center gap-2 text-gray-300">
                      <Thermometer className="w-4 h-4" />
                      Temperature
                    </span>
                    <span className={`font-bold ${selectedMiner.temp > 35 ? 'text-red-400' : 'text-green-400'}`}>
                      {selectedMiner.temp.toFixed(1)}°C
                    </span>
                  </div>

                  <div className="flex items-center justify-between">
                    <span className="flex items-center gap-2 text-gray-300">
                      <Droplets className="w-4 h-4" />
                      Humidity
                    </span>
                    <span className={`font-bold ${selectedMiner.humidity > 80 ? 'text-yellow-400' : 'text-green-400'}`}>
                      {selectedMiner.humidity.toFixed(1)}%
                    </span>
                  </div>

                  <div className="flex items-center justify-between">
                    <span className="flex items-center gap-2 text-gray-300">
                      <Radio className="w-4 h-4" />
                      Motion Sensor
                    </span>
                    <span className={`font-bold ${selectedMiner.motion ? 'text-green-400' : 'text-red-400'}`}>
                      {selectedMiner.motion ? 'Active' : 'No Motion'}
                    </span>
                  </div>

                  <div className="flex items-center justify-between">
                    <span className="flex items-center gap-2 text-gray-300">
                      <AlertCircle className="w-4 h-4" />
                      Object Detection
                    </span>
                    <span className={`font-bold ${selectedMiner.objDetected ? 'text-red-400' : 'text-green-400'}`}>
                      {selectedMiner.objDetected ? 'ALERT!' : 'Clear'}
                    </span>
                  </div>

                  <div className="flex items-center justify-between">
                    <span className="flex items-center gap-2 text-gray-300">
                      <MapPin className="w-4 h-4" />
                      Position
                    </span>
                    <span className="font-mono text-sm text-gray-400">
                      X:{selectedMiner.x} Y:{selectedMiner.y}
                    </span>
                  </div>
                </div>

                  {selectedMiner.objDetected && (
                    <div className="mt-4 bg-red-900/50 border border-red-500 rounded p-3 animate-pulse">
                      <div className="flex items-center gap-2 text-red-400 font-bold">
                        <Bell className="w-4 h-4" />
                        FALLING OBJECT DETECTED!
                      </div>
                    </div>
                  )}
                </div>
              </div>
            ) : (
              <div className="bg-gray-700 rounded-lg p-8 text-center">
                <Users className="w-16 h-16 mx-auto text-gray-500 mb-4" />
                <p className="text-gray-400 text-lg mb-2">No Helmet Data</p>
                <p className="text-gray-500 text-sm">
                  {connectionStatus === 'connected' 
                    ? 'Waiting for helmets to come online...' 
                    : 'Connect to server to view helmet data'}
                </p>
              </div>
            )}
          </div>

          {/* Alerts Panel */}
          <div className="lg:col-span-3 bg-gray-800 rounded-lg p-6">
            <h2 className="text-xl font-bold mb-4 flex items-center gap-2">
              <Bell className="w-5 h-5" />
              System Alerts
            </h2>
            <div className="space-y-2 max-h-64 overflow-y-auto">
              {alerts.length === 0 ? (
                <p className="text-gray-400 text-center py-4">No alerts - All systems normal</p>
              ) : (
                alerts.map((alert: { id: any; type: string; message: any; time: any; }) => (
                  <div
                    key={alert.id}
                    className={`p-3 rounded-lg flex items-start gap-3 ${
                      alert.type === 'danger' ? 'bg-red-900/30 border border-red-500' : 'bg-yellow-900/30 border border-yellow-500'
                    }`}
                  >
                    <AlertCircle className={`w-5 h-5 flex-shrink-0 mt-0.5 ${
                      alert.type === 'danger' ? 'text-red-400' : 'text-yellow-400'
                    }`} />
                    <div className="flex-1">
                      <p className="font-medium">{alert.message}</p>
                      <p className="text-xs text-gray-400 mt-1">{alert.time}</p>
                    </div>
                  </div>
                ))
              )}
            </div>
          </div>
        </div>

        {/* System Info */}
        <div className="mt-6 bg-gray-800 rounded-lg p-4">
          <h3 className="font-bold mb-2">System Features</h3>
          <div className="grid grid-cols-2 md:grid-cols-5 gap-4 text-sm">
            <div className="text-center">
              <div className="text-green-400 font-bold">LoRa</div>
              <div className="text-gray-400">Long Range Comms</div>
            </div>
            <div className="text-center">
              <div className="text-green-400 font-bold">GPS</div>
              <div className="text-gray-400">Location Tracking</div>
            </div>
            <div className="text-center">
              <div className="text-green-400 font-bold">Ultrasonic</div>
              <div className="text-gray-400">Object Detection</div>
            </div>
            <div className="text-center">
              <div className="text-green-400 font-bold">DHT22</div>
              <div className="text-gray-400">Temp & Humidity</div>
            </div>
            <div className="text-center">
              <div className="text-green-400 font-bold">PIR</div>
              <div className="text-gray-400">Motion Detection</div>
            </div>
          </div>
        </div>
      </div>
    </div>
  );
};

export default SmartMiningHelmet;