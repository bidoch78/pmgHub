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
        InvalidCommand:         4102,
        PairingReject:          4110
    });

    static getErrorMessage(error) {
        switch (error) {
            case this.procError.None:                 return "Success";
            case this.procError.InvalidData:          return "Invalid data";
            case this.procError.MissingTicket:        return "Missing ticket";
            case this.procError.InvalidTicket:        return "Invalid ticket";
            case this.procError.PairingNotAvailaible: return "Unauthorized";
            case this.procError.InternalError:        return "Internal error";
            case this.procError.PairingReject:        return "Pairing rejected";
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

            this._device.services.sendRegisteredAndPairingRequestDevicesToAdmin();

            return new WSClientSession.processReturn(WSClientSession.procError.None);

        }
        else {

            // Standard
            if (jsonMessage.data && jsonMessage.data.mac && jsonMessage.data.nonce && jsonMessage.data.signature) {

                console.log("Device connection - init");
                const device = devices.getPersistentDeviceByMAC(jsonMessage.data.mac);

                if (device) {
                    console.log(`Device ${jsonMessage.data.mac} found`);
                    //calculate signature
                    const expected = crypto.createHmac("sha256", Buffer.from(device.token, "hex")).update(jsonMessage.data.nonce, "utf8").digest("hex");
                    console.log(`Check Signature | token: ${device.token} | nonce:${jsonMessage.data.nonce}`);
                    if (expected == jsonMessage.data.signature) {
                        console.log(`Device connection - Signature validated`);
                        console.log(`Device ${jsonMessage.data.mac} accepted`);
                        //Update the connection device with device
                        devices.swapDevice(device, this._device);
                        this._device.nonce = jsonMessage.data.nonce; //keep the new nonce

                        devices.connectDevice(this._device);

                        //Send authentification data
                        const authData = {
                            nonce: this._device.nonce,
                            signature: crypto.createHmac("sha256", Buffer.from(this._device.token, "hex")).update(this._device.nonce, "utf8").digest("hex")
                        };

                        csManager.sendToDevice(this._device.uID, WSRxTx.dType.Json, { type: "device.authenticated", "data": authData });

                        //Update devices lists
                        this._device.services.sendRegisteredAndPairingRequestDevicesToAdmin();

                        return new WSClientSession.processReturn(WSClientSession.procError.None);

                    }  
                    else {
                        console.log(`Device connection - Signature error`);
                    }
                }
                else {
                    console.log(`Device connection - ${jsonMessage.data.mac} not found`);
                }

            }

            //////////////////////////////////////////////////
            // Pairing

            const pairing = this._device.services.getPairing();

            const checkPairing = pairing.checkDevicePairingConnect(jsonMessage.data);    
            if (checkPairing !== true) {
                return new WSClientSession.processReturn(WSClientSession.procError.PairingNotAvailaible, checkPairing);
            }
                        
            console.log("PAIRING - Request accepted");
                        
            this._device.mac = jsonMessage.data.mac.toLowerCase();

            //save the pairing request
            pairing.addPairingDevice(this._device, jsonMessage.data);

            this._rxtx.sendJson(this._ws, { type: "pairing.pending" });

            this._device.services.sendRegisteredAndPairingRequestDevicesToAdmin();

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

    pairingCode(jsonMessage) {

        if (this._device.isWebAdmin && jsonMessage.data && jsonMessage.data.uID) {
            
            const pairing = this._device.services.getPairing();
            const devices = this._device.services.getDevices();
            const csManager = this._device.services.getCSManager();

            const check = pairing.checkPairingCode(jsonMessage.data.uID, jsonMessage.data.code);
            if (check.validate) {

                //Device paired!!!
                const devicePaired = devices.getDeviceByuID(jsonMessage.data.uID);

                pairing.removePairindDevice(devicePaired);
                devicePaired.updateToken();
                devicePaired.generateNonce();
                devices.setPersistent(devicePaired, true);

                //Remove all previous MAC (if there is a token update)
                devices.cleanMACDevices(devicePaired);

                //Send authentification data
                const authData = {
                    token: devicePaired.token,
                    nonce: devicePaired.nonce,
                    signature: crypto.createHmac("sha256", Buffer.from(devicePaired.token, "hex")).update(devicePaired.nonce, "utf8").digest("hex")
                };

                csManager.sendToDevice(devicePaired.uID, WSRxTx.dType.Json, { type: "device.authenticated", "data": authData });

                //Update devices lists
                this._device.services.sendRegisteredAndPairingRequestDevicesToAdmin();

            }
            else {

                if (check.remainingAttempts) {
                    this._rxtx.sendJson(this._ws, { type: "pairing.wrongcode", "data": { 'uID': jsonMessage.data.uID , 'remainingAttempts': check.remainingAttempts } });
                }
                else {
                    //Reject
                    return new WSClientSession.processReturn(WSClientSession.procError.PairingReject);
                }

            }

            return new WSClientSession.processReturn(WSClientSession.procError.None);

        }

        return new WSClientSession.processReturn(WSClientSession.procError.InvalidCommand);

    }

    deviceReject(jsonMessage) {

        if (this._device.isWebAdmin && jsonMessage.data && jsonMessage.data.uID) {

            const devices = this._device.services.getDevices();
            const csManager = this._device.services.getCSManager();

            console.log("reject device: " + jsonMessage.data.uID);
            const deviceRejected = devices.getDeviceByuID(jsonMessage.data.uID);
            devices.setPersistent(deviceRejected, false);
            // if closing return true so it means websocket is connected so no need to send the list (it will be done automatically)
            if (!csManager.close(deviceRejected.uID, WSClientSession.procError.PairingReject, WSClientSession.getErrorMessage(WSClientSession.procError.PairingReject))) {
                this._device.services.sendRegisteredAndPairingRequestDevicesToAdmin();
            }

            return new WSClientSession.processReturn(WSClientSession.procError.None);

        }

        return new WSClientSession.processReturn(WSClientSession.procError.InvalidCommand);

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

                    case "pairing.code":
                        err = this.pairingCode(message);
                        break;

                    case "pairing.reject":
                    case "device.reject":
                        err = this.deviceReject(message);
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
