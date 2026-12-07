/********************
 * 
 * WebSocket Rx & Tx protocol
 * 
 * YBI 07/12/2026
 * 
 */

class WSRxTx {

    static dType = {
        Undefined: 0,
        Text: 1,
        Json: 2,
        Binary: 3
    };

    constructor() {
        this._data = null;
        this._currentType = WSRxTx.dType.Undefined;
    }

    readData(rawmessage, isBinary) {

        if (isBinary) {

        }
        else {

            this._data = rawmessage.toString();
            this._currentType = WSRxTx.dType.Text;

            if (this._data.startsWith("J:")) {
                this._currentType = WSRxTx.dType.Json;
                this._data = JSON.parse(this._data.substr(2));
            } else if (this._data.startsWith("S:")) {
                this._currentType = WSRxTx.dType.Text;
                this._data = this._data.substr(2);
            }

        }

    }

    getType() {
        return this._currentType;
    }

    getJson() {
        return this._data;
    }

    getBinary() {
        return this._data;
    }

    getData() {
        return this._data;
    }

    getText() {
        return this._data;
    }

    ///////////////////////// TX (it's more to follow esp32 classes) //

    sendJson(socket, data) {
        socket.send("J:" + JSON.stringify(data));
    }

    sendTxt(socket, data) {
        socket.send("S:" + data);
    }

    sendBinary(socket, data) {

    }

}

module.exports = WSRxTx;
