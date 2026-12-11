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
        constructor(code) {
            this.error = code;
            this.message = WSClientSession.getErrorMessage(code);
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



    }

    onMessage(rawMessage, isbinary) {

        this._rxtx.readData(rawMessage, isbinary);
        
        if (this.checkPingPong()) return;

        let err = new processReturn(procError.None);

        console.log("WSS Message:" + this._rxtx.getType());
        console.log(this._rxtx.getData());

        let boolInvalidCommand = false;
        // const pairing = this._device.services.getPairing();
        // const csManager = this._device.services.getCSManager();
        // const devices = this._device.services.getDevices();

        if (this._rxtx.getType() == WSRxTx.dType.Json) {

            let jsonDoc = { 'json': {} };

            if (!message.type) err = new processReturn(procError.InvalidData);

            if (err.code == procError.None) {

            let jsonDoc = { 'json': {} };

            switch(message.type) {

                case "device.connect":
                    


                    break;


            }

        }

        //     switch(message.type) {

        //         case "ping": break;
        //         case "webadmin.init":
                    
        //             //Check if the ticket is validated (tweak esp32)
        //             if (!(message.data && message.data.ticket)) {
        //                 this._ws.close(4104, "Ticket not found");
        //                 return;   
        //             }

        //             if (!this._device.services.getSessions().validateWsTicket(message.data.ticket)) {
        //                 this._ws.close(4103, "Invalid ticket");
        //                 return;
        //             }

        //             if (this._device.isWebAdmin) {
                    
        //                 const initData = { 'init': true, 'sensors': this._device.services.getSensors().get(), 'devices': devices.getDevices(true), 'units': this._device.services.getSensors().getAllUnits() };

        //                 //If some pairing device are waiting return them
        //                 if (pairing.pairingDeviceCount()) initData.pairingrequests = pairing.getPairingDevices(true);
                        
        //                 this._rxtx.sendJson(this._ws, { type: "initialize", data: initData });
        //                 csManager.broadcastToWebAdmin(WSRxTx.dType.Json, { type: "devices.list", "data": devices.getDevices(true) });

        //             }
        //             else {
        //                 boolInvalidCommand = true;
        //             }
        //             break;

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

        //             case "sensors.read":

        //                 if (this._device.isWebAdmin) {
        //                     this._device.startListenSensors();
        //                 }
        //                 else {
        //                     this._device.startListenSensors(Array.isArray(message.data) ? message.data : [], message.addSensorUnit);
        //                 }

        //                 break;

        //             case "device.identify":

        //                 if (this._device.isWebAdmin) {
        //                     if (message.data && message.data.uID) {
        //                         const device = devices.getDeviceByuID(message.data.uID);
        //                         if (device.persistent) {
        //                             csManager.sendToDevice(device.uID, WSRxTx.dType.Json, { type: "device.identify" });
        //                         }
        //                     }
        //                 }
        //                 else {
        //                     boolInvalidCommand = true;
        //                 }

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

        //             case "pairing.window":

        //                 if (this._device.isWebAdmin) {
                            
        //                     if (!pairing.windowIsOpened() && message.data == "start") {
        //                         console.log("Start Pairing");
        //                         pairing.openWindow();
        //                     }
        //                     else if (pairing.windowIsOpened() && message.data == "stop") {
        //                         console.log("Stop Pairing");
        //                         pairing.closeWindow();
        //                         //remove all pairing devices
        //                         this._device.services.removeAllPairingDevices();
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
        
        if (err.code != processReturn.None) this._ws.close(err.code, err.message);

    }

}

module.exports = WSClientSession;
