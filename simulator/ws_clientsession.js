/********************
 * 
 * WebSocket Client Session
 * YBI 11/10/2026
 * YBI 05/11/2026
 * 
 */
const WebSocket = require('ws');
const crypto = require("crypto");
const WSRxTx = require('./ws_webSocketRxTx');

class WSClientSession {

    static procError = Object.freeze({
        None:                   0,
        InternalError:          4000,
        InvalidData:            4101,
        MissingTicket:          4104,
        InvalidTicket:          4105,
        PairingNotAvailaible:   4103,
        InvalidCommand:         4102
    });

    static getErrorMessage(error) {
        switch (error) {
            case this.procError.None:                 return "Success";
            case this.procError.InvalidData:          return "Invalid data";
            case this.procError.MissingTicket:        return "Missing ticket";
            case this.procError.InvalidTicket:        return "Invalid ticket";
            case this.procError.PairingNotAvailaible: return "Unauthorized";
            case this.procError.InternalError:        return "Internal error";
            default:                                  return "Unknown error";
        }
    };

    static processReturn = class {
        constructor(code, message = null) {
            this.error = code;
            this.message = (message) ? message : WSClientSession.getErrorMessage(code);
        }
    };
    
    static chunkedJsonData = class {

        constructor(callback) {
            this._dataToSend = null;
            this._callback = callback;
        }

        add(data, islast) {

            if (!data) return;

            if (!this._dataToSend) this._dataToSend = { 'start': true, 'items': [] };

            for(let i = 0; i < data.length; i++) {
                const item = data[i];
                this._dataToSend["items"].push(item);
                if (this._dataToSend.items.length > 10) { // 10: simulate full buffer
                    if (islast && i == data.length-1) this._dataToSend["end"] = true;
                    this._callback(this._dataToSend);
                    this._dataToSend = { 'items': [] };
                }
            }
            
            if (islast) {
                if (this._dataToSend.items.length) {
                    this._dataToSend["end"] = true;
                    this._callback(this._dataToSend);
                }
                this._dataToSend = null;
            }

        }

    };

    constructor(device, ws) {

        this._ws = ws;
        this._device = device;
        this._rxtx = new WSRxTx();

        // Correct :
        ws.on('message', (data, isbinary) => {
            this.onMessage(data, isbinary);
        });

    }

    getDevice() { return this._device; }
    getWebSocket() { return this._ws; }
    getId() { return this._device.uID; }
    getRxTx() { return this._rxtx; }

    destroyWebSocket() {
        this._ws = null;
    }

    isConnected() {
        return this._device.connected && (this._ws && this._ws.readyState === WebSocket.OPEN);
    }

    checkPingPong() {

        if (this._rxtx.getType() == WSRxTx.dType.Json) {

            const message = this._rxtx.getJson();
            if (message.type == "ping") {
                this._rxtx.sendJson(this._ws, { type: "pong" });
                return true;
            }

        }
        else if (this._rxtx.getType() == WSRxTx.dType.Text) {

            if (message == "ping") {
                this._rxtx.sendTxt(this._ws, "pong");
                return true;
            }
            else if (message == "S:ping") {
                this._rxtx.sendTxt(this._ws, "S:pong");
                return true;
            }

        }

        return false;

    }

    deviceConnect(jsonMessage) {

        if (!(jsonMessage.data)) return new WSClientSession.processReturn(WSClientSession.procError.InvalidData);

        const csManager = this._device.services.getCSManager();
        const devices = this._device.services.getDevices();

        if (this._device.isWebAdmin && jsonMessage.data.admin === true) {

            //Check if the ticket is validated (tweak esp32)
            if (!(jsonMessage.data.ticket)) return new WSClientSession.processReturn(WSClientSession.procError.MissingTicket);

            if (!this._device.services.getSessions().validateWsTicket(jsonMessage.data.ticket)) return new WSClientSession.processReturn(WSClientSession.procError.InvalidTicket);

            let chunked = new WSClientSession.chunkedJsonData((data) => {
                this._rxtx.sendJson(this._ws, { type: "init.sensorunit", data: data });
            } );

            chunked.add(this._device.services.getSensors().get());
            chunked.add(this._device.services.getSensors().getAllUnits(true), true);

            chunked = new WSClientSession.chunkedJsonData((data) => {
                csManager.broadcastToWebAdmin(WSRxTx.dType.Json, { type: "devices.list", "data": data });
            } );

            chunked.add(devices.getDevices(true), true);

            // //If some pairing device are waiting return them
            // if (pairing.pairingDeviceCount()) initData.pairingrequests = pairing.getPairingDevices(true);                        

            return new WSClientSession.processReturn(WSClientSession.procError.None);

        }
        else {
            
            const pairing = this._device.services.getPairing();

        //                 // Standard
        //                 if (message.data && message.data.mac && message.data.nonce && message.data.signature) {

        //                     console.log("Device connection - init");
        //                     const device = devices.getPersistentDeviceByMAC(message.data.mac);

        //                     if (device) {
        //                         console.log(`Device ${message.data.mac} found`);
        //                         //calculate signature
        //                         const expected = crypto.createHmac("sha256", Buffer.from(device.token, "hex")).update(message.data.nonce, "utf8").digest("hex");
        //                         console.log(`${device.token} - ${message.data.nonce}`);
        //                         if (expected == message.data.signature) {
        //                             console.log(`Device connection - Signature validated`);
        //                             console.log(`Device ${message.data.mac} accepted`);
        //                             //Update the connection device with device
        //                             devices.swapDevice(device, this._device);
        //                             this._device.nonce = message.data.nonce; //keep the new nonce
        //                             this._rxtx.sendJson(this._ws, { type: "device.authenticated", "data": devices.connectDevice(this._device, false) });
        //                             csManager.broadcastToWebAdmin(WSRxTx.dType.Json, { type: "devices.list", "data": devices.getDevices(true) });
        //                             break;
        //                         }  
        //                         else {
        //                             console.log(`Device connection - Signature error`);
        //                         }
        //                     }
        //                     else {
        //                         console.log(`Device connection - ${message.data.mac} not found`);
        //                     }

        //                 }

            //////////////////////////////////////////////////
            // Pairing

            const checkPairing = pairing.checkDevicePairingConnect(jsonMessage.data);    
            if (checkPairing !== true) {
                return new WSClientSession.processReturn(WSClientSession.procError.PairingNotAvailaible, checkPairing);
            }
                        
            console.log("PAIRING - Request accepted");
                        
            this._device.mac = jsonMessage.data.mac.toLowerCase();

            //save the pairing request
            pairing.addPairingDevice(this._device, jsonMessage.data);

            // Return to all WebAdmin the list of pairing devices
            let chunked = new WSClientSession.chunkedJsonData((data) => {
                csManager.broadcastToWebAdmin(WSRxTx.dType.Json, { type: "pairing.requests", "data": data });
            } );

            chunked.add(pairing.getPairingDevices(true), true);

            return new WSClientSession.processReturn(WSClientSession.procError.None);

        }
        
        return new WSClientSession.processReturn(WSClientSession.procError.InvalidCommand);

    }

    sensorsRead(jsonMessage) {

        //Check if the ticket is validated (tweak esp32)
        const start = (jsonMessage.data && jsonMessage.data == "stop") ? false: true;

        if (!start) {
            this._device.stopListenSensors();
            return new WSClientSession.processReturn(WSClientSession.procError.None);
        }

        if (this._device.isWebAdmin) {
            this._device.startListenAllSensors();
        }
        else {
            this._device.startListenSensors(Array.isArray(message.data) ? message.data : [], message.addSensorUnit);
        }
        
        return new WSClientSession.processReturn(WSClientSession.procError.None);

    }

    pairingWindows(jsonMessage) {

        if (!this._device.isWebAdmin) return new WSClientSession.processReturn(WSClientSession.procError.InvalidCommand);
        
        const pairing = this._device.services.getPairing();

        if (!pairing.windowIsOpened() && jsonMessage.data == "start") {
            console.log("Start Pairing");
            pairing.openWindow();
        }
        else if (pairing.windowIsOpened() && jsonMessage.data == "stop") {
            console.log("Stop Pairing");
            pairing.closeWindow();
            //remove all pairing devices
            this._device.services.removeAllPairingDevices();
        }
        
        return new WSClientSession.processReturn(WSClientSession.procError.None);

    }

    deviceIdentify(jsonMessage) {

        if (!this._device.isWebAdmin) return new WSClientSession.processReturn(WSClientSession.procError.InvalidCommand);
        
        if (jsonMessage.data && jsonMessage.data.uID) {
            const devices = this._device.services.getDevices();
            const device = devices.getDeviceByuID(jsonMessage.data.uID);
            if (device && (device.persistent || device.isWebAdmin)) {
                this._device.services.getCSManager().sendToDevice(device.uID, WSRxTx.dType.Json, { type: "device.identify" });
            }
        }

        return new WSClientSession.processReturn(WSClientSession.procError.None);

    }

    onMessage(rawMessage, isbinary) {

        this._rxtx.readData(rawMessage, isbinary);
        
        if (this.checkPingPong()) return;

        let err = new WSClientSession.processReturn(WSClientSession.procError.None);

        console.log("WSS Message:" + this._rxtx.getType());
        console.log(this._rxtx.getData());

        if (this._rxtx.getType() == WSRxTx.dType.Json) {

            let message = this._rxtx.getJson();

            if (!message.type) err = new WSClientSession.processReturn(WSClientSession.procError.InvalidData);

            if (err.error == WSClientSession.procError.None) {
            
                switch(message.type) {

                    case "device.connect":
                        err = this.deviceConnect(message);
                        break;

                    case "sensors.read":
                        err = this.sensorsRead(message);
                        break;

                    case "pairing.window":
                        err = this.pairingWindows(message);
                        break;

                    case "device.identify":
                        err = this.deviceIdentify(message);
                        break;

                }

            }

      
        //         case "sensor.resetuservalues":

        //             if (this._device.isWebAdmin) {
        //                 this._device.services.getSensors().resetUserData();
        //             }
        //             else {
        //                 boolInvalidCommand = true;
        //             }
        //             break;

        //         case "sensor.setuservalue":

        //                 if (this._device.isWebAdmin) {
        //                     if (message.data) {
        //                         this._device.services.getSensors().addUserData(message.data.sensor, message.data.unit, message.data.value, message.data.voltage);
        //                     }
        //                 }
        //                 else {
        //                     boolInvalidCommand = true;
        //                 }
        //                 break;

        //             case "sensors.get":

        //                 const sensorsList = Array.isArray(message.data) ? message.data : [];
        //                 this._rxtx.sendJson(this._ws, { type: "sensors.list", "data": this._device.services.getSensors().get(sensorsList, true) });
        //                 break;

        //             case "sensors.setunit":
        //                 this._device.updateUnitSensors(message.data);
        //                 break;

       

        //             case "device.setname":

        //                 if (this._device.isWebAdmin) {
        //                     if (message.data && message.data.uID && message.data.name !== null) {
        //                         const device = devices.getDeviceByuID(message.data.uID);
        //                         if (device.persistent) {
        //                             device.name = message.data.name;
        //                             devices.save();
        //                             csManager.broadcastToWebAdmin(WSRxTx.dType.Json, { type: "devices.list", "data": devices.getDevices(true) });
        //                         }
        //                     }
        //                 }
        //                 else {
        //                     boolInvalidCommand = true;
        //                 }

        //                 break;

        //             case "pairing.reject":
        //             case "device.reject":

        //                 if (this._device.isWebAdmin) {
        //                     if (message.data && message.data.uID) {
        //                         console.log("reject device: " + message.data.uID);
        //                         const deviceRejected = devices.getDeviceByuID(message.data.uID);
        //                         devices.setPersistent(deviceRejected, false);
        //                         if (!csManager.close(deviceRejected.uID)) {
        //                             //if return false, device is not connected so clean here
        //                             devices.unregister(deviceRejected);
        //                             csManager.broadcastToWebAdmin(WSRxTx.dType.Json, { type: "devices.list", "data": devices.getDevices(true) });
        //                         }
        //                     }
        //                 }
        //                 else {
        //                     boolInvalidCommand = true;
        //                 }

        //                 break;

            
        //             case "pairing.code":
                        
        //                 if (this._device.isWebAdmin) {
        //                     if (message.data && message.data.uID) {
                                
        //                         const check = pairing.checkPairingCode(message.data.uID, message.data.code);
        //                         if (check.validate) {

        //                             //Device paired!!!
        //                             console.log("Device accepted");

        //                             const devicePaired = devices.getDeviceByuID(message.data.uID);

        //                             pairing.removePairindDevice(devicePaired);
        //                             devicePaired.updateToken();
        //                             devices.setPersistent(devicePaired, true);

        //                             const devicePairedWS = csManager.getById(devicePaired.uID);
        //                             devicePairedWS.client.getRxTx().sendJson(devicePairedWS.client.getWebSocket(), { type: "sensors.list", "data": this._device.services.getSensors().get(sensorsList, true) });

        //                             //Remove all previous MAC (if there is a token update)
        //                             devices.cleanMACDevices(devicePaired);

        //                             //Update pairing list on webAdmin
        //                             csManager.broadcastToWebAdmin(WSRxTx.dType.Json, { type: "pairing.requests", "data": pairing.getPairingDevices(true) });
        //                             csManager.broadcastToWebAdmin(WSRxTx.dType.Json, { type: "devices.list", "data": devices.getDevices(true) });

        //                         }
        //                         else {
        //                             if (check.remainingAttempts) {
        //                                 this._rxtx.sendJson(this._ws, { type: "pairing.wrongcode", "data": { 'uID': message.data.uID , 'remainingAttempts': check.remainingAttempts } });
        //                             }
        //                             else {
        //                                 //Reject
        //                                 csManager.close(message.data.uID);
        //                             }
        //                         }

        //                     }
        //                 }
        //                 else {
        //                     boolInvalidCommand = true;
        //                 }
        //                 break;

        //             case "device.connect":

        //                 // Standard
        //                 if (message.data && message.data.mac && message.data.nonce && message.data.signature) {

        //                     console.log("Device connection - init");
        //                     const device = devices.getPersistentDeviceByMAC(message.data.mac);

        //                     if (device) {
        //                         console.log(`Device ${message.data.mac} found`);
        //                         //calculate signature
        //                         const expected = crypto.createHmac("sha256", Buffer.from(device.token, "hex")).update(message.data.nonce, "utf8").digest("hex");
        //                         console.log(`${device.token} - ${message.data.nonce}`);
        //                         if (expected == message.data.signature) {
        //                             console.log(`Device connection - Signature validated`);
        //                             console.log(`Device ${message.data.mac} accepted`);
        //                             //Update the connection device with device
        //                             devices.swapDevice(device, this._device);
        //                             this._device.nonce = message.data.nonce; //keep the new nonce
        //                             this._rxtx.sendJson(this._ws, { type: "device.authenticated", "data": devices.connectDevice(this._device, false) });
        //                             csManager.broadcastToWebAdmin(WSRxTx.dType.Json, { type: "devices.list", "data": devices.getDevices(true) });
        //                             break;
        //                         }  
        //                         else {
        //                             console.log(`Device connection - Signature error`);
        //                         }
        //                     }
        //                     else {
        //                         console.log(`Device connection - ${message.data.mac} not found`);
        //                     }

        //                 }

        //                 //////////////////////////////////////////////////
        //                 // Pairing

        //                 const checkPairing = pairing.checkDevicePairingConnect(message.data);    
        //                 if (checkPairing !== true) {
        //                     this._rxtx.sendJson(this._ws, { type: "pairing.rejected", "data": checkPairing });
        //                     this._ws.close(4103, "Pairing not available");
        //                     return;
        //                 }
                        
        //                 console.log("PAIRING - Request accepted");
                        
        //                 this._device.mac = message.data.mac.toLowerCase();

        //                 //save the pairing request
        //                 pairing.addPairingDevice(this._device, message.data);

        //                 // Return to all WebAdmin the list of pairing devices
        //                 csManager.broadcastToWebAdmin(WSRxTx.dType.Json, { type: "pairing.requests", "data": pairing.getPairingDevices(true) });

        //                 this._rxtx.sendJson(this._ws, { type: "pairing.pending", "data": null });

        //                 break;

        //         default:
        //             boolInvalidCommand = true;
        //     }
        
        // }
        // else if (this._rxtx.getType() == WSRxTx.dType.Text) {

        }

        if (err.error != WSClientSession.procError.None) this._ws.close(err.error, err.message);

    }

}

module.exports = WSClientSession;
