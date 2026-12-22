class Sensors {

    static rates = {
        LOW: 1000,
        MEDIUM: 300,
        HIGH: 100
    };

    static sensorId = {
        ENGINE_AIRPRESSURE: 1,
        ENGINE_COOLANTTEMP: 2,
        ENGINE_WB_LEFT: 3,
        ENGINE_WB_RIGHT: 4,
        ENGINE_OIL_PRESSURE: 5,
        FUEL_PRESSURE: 6,
        FUEL_LEVEL: 7,
        TRANS_OIL_TEMP: 8,
        TRANS_SOL_A: 9,
        TRANS_SOL_B: 10,
        TRANS_SOL_LC: 11,
        TRANS_GEARSEL_NA: 12,
        TRANS_GEARSEL_1: 13,
        TRANS_GEARSEL_2: 14,
        TRANS_GEARSEL_D: 15,
        TRANS_GEARSEL_R: 16,
        ENV_DAYNIGHT: 17,
        FUEL_LEVEL_LOW: 18,
        TRANS_GEARSEL: 19,
        TRANS_SELECTOR: 20
    };

    constructor(services) {

        this._services = services;
        this._lastUpdate = null;

        this._sensors = [
            { info: { id: Sensors.sensorId.ENGINE_AIRPRESSURE, category: "ENGINE", name: "Air Pressure", type: "pressure", rate: Sensors.rates.HIGH }, sim: { dtype: 'range', data: [ 0, 5], out: [ -0.5, 2], unit: 'psi' }, unit: null, read: null, _data: null },
            { info: { id: Sensors.sensorId.ENGINE_COOLANTTEMP, category: "ENGINE", name: "Coolant Temperature", type: "temperature", rate: Sensors.rates.LOW }, sim: { dtype: 'range', data: [ 0, 5 ], out: [ 0, 120 ], unit: 'celcius' }, unit: null, read: null, _data: null },
            { info: { id: Sensors.sensorId.ENGINE_WB_LEFT, category: "ENGINE", name: "WB Left", type: "fuelmixture", rate: Sensors.rates.HIGH }, sim: { dtype: 'range', data: [ 0, 5 ], out: [ 0.68, 1.36 ], unit: 'fuelmixture' }, unit: null, read: null, _data: null },
            { info: { id: Sensors.sensorId.ENGINE_WB_RIGHT, category: "ENGINE", name: "WB Right", type: "fuelmixture", rate: Sensors.rates.HIGH }, sim: { dtype: 'range', data: [ 0, 5 ], out: [ 0.68, 1.36 ], unit: 'fuelmixture' }, unit: null, read: null, _data: null },
            { info: { id: Sensors.sensorId.ENGINE_OIL_PRESSURE, category: "ENGINE", name: "Oil Pressure", type: "pressure", rate: Sensors.rates.MEDIUM }, sim: { dtype: 'range', data: [ 0, 5 ], out: [ 0, 7 ], unit: 'psi' }, unit: null, read: null, _data: null },

            { info: { id: Sensors.sensorId.FUEL_PRESSURE, category: "FUEL", name: "Fuel Pressure", type: "pressure", rate: Sensors.rates.MEDIUM }, sim: { dtype: 'range', data: [ 0, 5 ], out: [ 0, 5 ], unit: 'psi' }, unit: null, read: null, _data: null },
            { info: { id: Sensors.sensorId.FUEL_LEVEL, category: "FUEL", name: "Fuel Level", type: "percentage", rate: Sensors.rates.LOW }, sim: { dtype: 'range', data: [ 0, 12 ], out: [ 0, 100 ], unit: 'percentage' }, unit: null, read: null, _data: null },
        
            { info: { id: Sensors.sensorId.TRANS_OIL_TEMP, category: "TRANSMISSION", name: "T. Oil Temperature", type: "temperature", rate: Sensors.rates.MEDIUM }, sim: { dtype: "range", data: [ 0, 12 ], out: [ 0, 120 ], unit: 'celcius' }, unit: null, read: null, _data: null },
            { info: { id: Sensors.sensorId.TRANS_SOL_A, category: "TRANSMISSION", name: "T. SolA", type: "bool", rate: Sensors.rates.MEDIUM }, sim: { dtype: "pull", data: [ 0, 12 ], out: [ 0, 1 ], unit: 'bool' }, unit: null, read: null, _data: null },
            { info: { id: Sensors.sensorId.TRANS_SOL_B, category: "TRANSMISSION", name: "T. SolB", type: "bool", rate: Sensors.rates.MEDIUM }, sim: { dtype: "pull", data: [ 0, 12 ], out: [ 0, 1 ], unit: 'bool' }, unit: null, read: null, _data: null },
            { info: { id: Sensors.sensorId.TRANS_SOL_LC, category: "TRANSMISSION", name: "T. SolLC", type: "bool", rate: Sensors.rates.MEDIUM }, sim: { dtype: "pull", data: [ 0, 12 ], out: [ 0, 1 ], unit: 'bool' }, unit: null, read: null, _data: null },
            { info: { id: Sensors.sensorId.TRANS_GEARSEL_NA, category: "TRANSMISSION", name: "T. Selector NA", type: "bool", rate: Sensors.rates.MEDIUM }, sim: { dtype: "pull", data: [ 0, 12 ], out: [ 0, 1 ], unit: 'bool' }, unit: null, read: null, _data: null },
            { info: { id: Sensors.sensorId.TRANS_GEARSEL_1, category: "TRANSMISSION", name: "T. Selector 1", type: "bool", rate: Sensors.rates.MEDIUM }, sim: { dtype: "pull", data: [ 0, 12 ], out: [ 0, 1 ], unit: 'bool' }, unit: null, read: null, _data: null },
            { info: { id: Sensors.sensorId.TRANS_GEARSEL_2, category: "TRANSMISSION", name: "T. Selector 2", type: "bool", rate: Sensors.rates.MEDIUM }, sim: { dtype: "pull", data: [ 0, 12 ], out: [ 0, 1 ], unit: 'bool' }, unit: null, read: null, _data: null },
            { info: { id: Sensors.sensorId.TRANS_GEARSEL_D, category: "TRANSMISSION", name: "T. Selector D", type: "bool", rate: Sensors.rates.MEDIUM }, sim: { dtype: "pull", data: [ 0, 12 ], out: [ 0, 1 ], unit: 'bool' }, unit: null, read: null, _data: null },
            { info: { id: Sensors.sensorId.TRANS_GEARSEL_R, category: "TRANSMISSION", name: "T. Selector R", type: "bool", rate: Sensors.rates.MEDIUM }, sim: { dtype: "pull", data: [ 0, 12 ], out: [ 0, 1 ], unit: 'bool' }, unit: null, read: null, _data: null },

            { info: { id: Sensors.sensorId.ENV_DAYNIGHT, category: "ENV", name: "Day/Night", type: "bool", rate: Sensors.rates.LOW }, sim: { dtype: "pull", data: [ 0, 5 ], out: [ 0, 1 ], unit: 'bool' }, unit: null, read: null, _data: null },

            // Virtual sensors
            { info: { id: Sensors.sensorId.TRANS_GEARSEL, category: "TRANSMISSION", name: "T. Gear", type: "virtual", rate: Sensors.rates.MEDIUM }, sim: { dtype: "virtual", data: null, out: [], unit: 'default' }, unit: null, read: null, _data: null },
            { info: { id: Sensors.sensorId.TRANS_SELECTOR, category: "TRANSMISSION", name: "T. Selector", type: "virtual", rate: Sensors.rates.MEDIUM }, sim: { dtype: "virtual", data: null, out: [], unit: 'default' }, unit: null, read: null, _data: null },
            { info: { id: Sensors.sensorId.FUEL_LEVEL_LOW, category: "FUEL", name: "Fuel Low Warning", type: "virtual", rate: Sensors.rates.LOW }, sim: { dtype: "virtual", data: null, out: [], unit: 'bool' }, unit: null, read: null, _data: null }

        ];

        this._sensorById = new Map();

        this._userData = null; // FOR DEBUG ONLY

        // Initialize data + unit
        for (const item of this._sensors) {
            this._sensorById.set(item.info.id, item);
            item.unit = this.getUnits(item.info.type)[0];
            item.unit['default'] = true;
            item.read = { 'voltage': 0, 'value': 0, 'srate': 0 };
            item._data = { 'lastread': null, 'count': 0  }
        }

        // this.addUserData("trans.sol-a", "", null, 0);
        // this.addUserData("trans.sol-b", "", null, 0);
        // this.addUserData("trans.sol-lockconv", "", null, 0);
        // this.addUserData("trans.gearsel-na", "", null, 0);
        // this.addUserData("trans.gearsel-1", "", null, 0);
        // this.addUserData("trans.gearsel-2", "", null, 0);
        // this.addUserData("trans.gearsel-d", "", null, 0);
        // this.addUserData("trans.gearsel-r", "", null, 12);

    }

    /**
     * 
     * @param {*} type 
     * @returns 
     *  
     *  First item is unit used by the hub (initial value)
     * 
     */
    getUnits(type, defaultUnit) {

        let units = null;

        switch(type) {
            case "bool":
                units = [{ type: type, typename: type, id: 'on', 'name': 'SW', decimals: 0, 'default': defaultUnit == "on" }];
                break;
            case "pressure": 
                units = [{ type: type, typename: type, id: 'bar', 'name': 'Bar', decimals: 2, 'default': defaultUnit == "bar" }, { type: type, typename: type, id: 'psi', 'name': 'PSI', decimals: 2, 'default': defaultUnit == "psi" }];
                break;
            case "temperature":
                units = [{ type: type, typename: type, id: 'celsius', 'name': '°C', decimals: 0, 'default': defaultUnit == "celsius" }, { type: type, typename: type, id: 'fahrenheit', 'name': '°F', decimals: 0, 'default': defaultUnit == "fahrenheit" }];                
                break;
            case "percentage":
                units = [{ type: type, typename: type, id: 'pct', 'name': '%', decimals: 0, 'default': defaultUnit == "pct" }];
                break;
            case "fuelmixture":
                units = [{ type: type, typename: type, id: 'lambda', 'name': 'λ', decimals: 2, 'default': defaultUnit == "lambda" }, { type: type, typename: type, id: 'afr', 'name': 'AFR', decimals: 2, 'default': defaultUnit == "afr" }];
                break;
            default:
                units = [{ type: type, typename: type, id: '-', 'name': '', decimals: 0, 'default': defaultUnit == "-" }];
                
        }

        return units;

    }

    getAllUnits(adddatatype = false) {

        const allUnits = {};

        for (const item of this._sensors) {
            const info = item.info;
            if (!allUnits[info.type]) allUnits[info.type] = this.getUnits(info.type, (item.unit ? item.unit.id : null) );
        }

        const returnList = [];
        for(const key in allUnits) {
            const retData = { 'type': key, 'units': allUnits[key] };
            if (adddatatype) retData["_t"] = "u";
            returnList.push(retData);
        }

        return returnList;

    }

    getUnit(type, uId) {

        const units = this.getUnits(type);
        if (!units) return null;

        for(const unit of units) {
            if (unit.id == uId) return unit;
        }

        return false;

    }

    convertValue(value, fromUnit, toUnit) {

        if (!fromUnit || !toUnit || fromUnit.id == toUnit.id || fromUnit.type != toUnit.type) return value;
        return this.transformUnit(value, fromUnit.type, fromUnit.id, toUnit.id);

    }

    transformUnit(value, type, fromUnit, toUnit) {

        if (fromUnit == toUnit) return value;

        if (type == "temperature") {

            if (fromUnit == "celsius") return (value * 9 / 5) + 32;
            if (fromUnit == "fahrenheit") return (value - 32) * 5 / 9;

        }
        else if (type == "pressure") {

            if (fromUnit == "bar") return value * 14.5038;
            if (fromUnit == "psi") return value * 0.0689476;

        }
        else if (type == "fuelmixture") {

            if (fromUnit == "lambda") return value * 14.7;
            if (fromUnit == "afr") return value / 14.7;

        }

        return value;
        
    }    

    find(id) {
        return this._sensorById.get(id);
    }

    get(ids = null, withAllUnits = false) {

        const retSensors = [];
        for (const item of this._sensors) {
            if (!ids || ids.includes(item.info.id)) {
                if (withAllUnits) {
                    retSensors.push({ _t: "s", sensor: item.info, units: this.getUnits(item.info.type, item.unit ? item.unit.id : null) } );
                }
                else {
                    retSensors.push({ _t: "s", sensor: item.info, unit: item.unit } );
                }
            }
        }
        return retSensors;

    }

    randomToggle(min, max) { return Math.random() < 0.5 ? min : max; }
    random(min, max) { return min + Math.random() * (max - min); }

    convertLinar(value, min, max, outMin, outMax) {
        
        const ratio = (value - min) / (max - min);
        const result = outMin + ratio * (outMax - outMin);
        
        //never before min and after max
        return Math.min(Math.max(result, Math.min(outMin, outMax)), Math.max(outMin, outMax));

    }

    roundValue(value, decimals = 2) {
        return Math.round(value * 10 ** decimals) / 10 ** decimals;
    }

    getReadDataOf(ids) {

        const sensorsVoltage = new Map();

        if (!Array.isArray(ids)) return sensorsVoltage;

        for (const item of this._sensors) {

            if (ids.includes(item.info.id)) {
                sensorsVoltage.set(item.info.id, item.read);
            }

        }

        return sensorsVoltage;

    }

    update() {

        const now = Date.now();

        if (!this._lastUpdate) this._lastUpdate = now;

        const elapsed = now - this._lastUpdate;
        const updateSrate = elapsed >= 1000;

        const virtuals = [];
        for (const item of this._sensors) {

            // Calcul du srate et reset
            if (updateSrate) {
                item.read.srate = Math.round(item._data.count * 1000 / elapsed);
                item._data.count = 0;
            }

            // Fréquence d'acquisition
            if (item._data.lastread && (now - item._data.lastread) < item.info.rate) continue;

            item._data.lastread = now;
            item._data.count++;

            ///////////////////////////////////////////////////////
            //Read sensors
            ///////////////////////////////////////////////////////

            if (item.info.type == "virtual") { 
                virtuals.push(item);
                continue;
            }

            item.read.voltage = null;
            item.read.value = null;

            switch(item.sim.dtype) {
                case "range":
                    item.read.voltage = this.roundValue(this.random(item.sim.data[0], item.sim.data[1]));
                    break;
                case "pull":
                    item.read.voltage = this.roundValue(this.randomToggle(item.sim.data[0], item.sim.data[1]));
                    break;
            }

            const userData = (this._userData) ? this._userData.get(item.info.id) : null;
            if (userData != null && userData != undefined) item.read.voltage = userData;

            let value = 0;

            switch(item.info.type) {
                
                case "bool": 
                    value = (item.read.voltage == item.sim.data[0]) ? item.sim.out[0] : item.sim.out[1];
                    break;
                //linear conversion
                case "pressure": 
                case "temperature":
                case "percentage":
                case "fuelmixture":
                    value = this.convertLinar(item.read.voltage, item.sim.data[0], item.sim.data[1], item.sim.out[0], item.sim.out[1]);
                    break;

            }

            if (value !== null) {

                item.read.value = this.roundValue(this.transformUnit(value, item.type, item.sim.unit, item.unit), item.unit.decimals);

            }

        }

        // Virtual sensors
        let sensorsData = null;
        for (const item of virtuals) {

            let sensorsToRead = null;

            switch(item.info.id) {

                case Sensors.sensorId.TRANS_GEARSEL:

                    /* if trans.gearsel-na != 0

                            if trans.sol-a = 1 && trans.sol-b = 1
                                value = 1
                            else if trans.sol-a = 0 && trans.sol-b = 1
                                value = 2
                            else if trans.sol-a = 0 && trans.sol-b = 0
                                value = 3
                            else if trans.sol-a = 1 && trans.sol-b = 0

                                if (trans.sol-lockconv = 1) 
                                    value = 5
                                else 
                                    value = 4

                    else
                            value = "-"
                    */
                    
                    sensorsToRead = [ Sensors.sensorId.TRANS_GEARSEL_NA, Sensors.sensorId.TRANS_SOL_A, Sensors.sensorId.TRANS_SOL_B, Sensors.sensorId.TRANS_SOL_LC, Sensors.sensorId.TRANS_GEARSEL_R ];
                    sensorsData = this.getReadDataOf(sensorsToRead);

                    const na = sensorsData.has(Sensors.sensorId.TRANS_GEARSEL_NA) && sensorsData.get(Sensors.sensorId.TRANS_GEARSEL_NA).value === 1;

                    // default
                    item.read.value = "-";

                    if (na) {
                        item.read.value = 0;
                    }
                    else {

                        const rev = sensorsData.has(Sensors.sensorId.TRANS_GEARSEL_R) && sensorsData.get(Sensors.sensorId.TRANS_GEARSEL_R).value;
                        if (rev) {
                            item.read.value = 1;
                            break;
                        }
                        
                        const sola = sensorsData.has(Sensors.sensorId.TRANS_SOL_A) && sensorsData.get(Sensors.sensorId.TRANS_SOL_A).value;
                        const solb = sensorsData.has(Sensors.sensorId.TRANS_SOL_B) && sensorsData.get(Sensors.sensorId.TRANS_SOL_B).value;

                        if (sola && solb) {
                            item.read.value = 1;
                        }
                        else if (sola === 0 && solb) {
                            item.read.value = 2;
                        }
                        else if (sola === 0 && solb === 0) {
                            item.read.value = 3;
                        }
                        else if (sola && solb === 0) {
                            
                            const sollc = sensorsData.has(Sensors.sensorId.TRANS_SOL_LC) && sensorsData.get(Sensors.sensorId.TRANS_SOL_LC).value == 1;
                            item.read.value = sollc ? 5 : 4;
                        
                        }

                    }
                    break;

                case Sensors.sensorId.TRANS_SELECTOR:

                    /*  trans.gearsel-na & trans.gearsel-1 & trans.gearsel-2 & trans.gearsel-d & trans.gearsel-r */

                    sensorsToRead = [ Sensors.sensorId.TRANS_GEARSEL_NA, Sensors.sensorId.TRANS_GEARSEL_D, Sensors.sensorId.TRANS_GEARSEL_R, Sensors.sensorId.TRANS_GEARSEL_1, Sensors.sensorId.TRANS_GEARSEL_2 ];
                    sensorsData = this.getReadDataOf(sensorsToRead);

                    // default
                    item.read.value = "-";

                    for(const sel of sensorsToRead) {
                        if (sensorsData.has(sel) && sensorsData.get(sel).value) {
                            switch(sel) {
                                case Sensors.sensorId.TRANS_GEARSEL_NA: item.read.value = "NA"; break;
                                case Sensors.sensorId.TRANS_GEARSEL_D: item.read.value = "D"; break;
                                case Sensors.sensorId.TRANS_GEARSEL_R: item.read.value = "R"; break;
                                case Sensors.sensorId.TRANS_GEARSEL_1: item.read.value = "1"; break;
                                case Sensors.sensorId.TRANS_GEARSEL_2: item.read.value = "2"; break;
                            }
                            break;
                        }
                    }
                    break;

                case Sensors.sensorId.FUEL_LEVEL_LOW:

                    sensorsToRead = [ Sensors.sensorId.FUEL_LEVEL ];
                    sensorsData = this.getReadDataOf(sensorsToRead);                    

                    const flevel = sensorsData.has(Sensors.sensorId.FUEL_LEVEL) && sensorsData.get(Sensors.sensorId.FUEL_LEVEL).value;
                    item.read.value = (flevel <= 10) ? 1 : 0;

                    break;

            }

        }

        if (updateSrate) this._lastUpdate = now;

    }

    convertSensor(id, value, toUnit, applyformat = true) {

        const sensorInfo = this._sensorById.get(id);
        if (!sensorInfo) return value;

        const sensorType = sensorInfo.info.type;

        const toUnitObj = this.getUnit(sensorType, toUnit);
        const convValue = this.convertValue(value, sensorInfo.unit, toUnitObj);

        return (!applyformat) ? value : this.roundValue(convValue, toUnitObj ? toUnitObj.decimals : 2);

    }

    getValues() {

        const valueSensors = new Map();

        for (const item of this._sensors) valueSensors.set(item.info.id, item.read);

        return valueSensors;

    }

    /*********************** */
    /** FOR DEBUG ONLY */

    resetUserData() {
        if (this._userData) this._userData.clear();
        this._userData = null;
    }

    addUserData(sensorId, unitId, value, voltage) {

        // get sensor detail
        const sensor = this._sensorById.get(sensorId);
        if (!sensor) return;

        // get default unit
        const unit = sensor.unit;
        if (!unit) return;

        ////////////////////////////////
        
        let sensorVoltage = voltage;

        if (voltage == null) {
            if (value != null) {
                let sensorValue = value;
                //calculate voltage
                //First convertion in the default unit
                let convValue = this.transformUnit(sensorValue, unit.type, unitId, unit.id);
                console.log(`${sensorValue} - ${unit.type} - from unit ${unitId} to ${unit.id} = ${convValue} `);

                //Convert into voltage
                switch(sensor.info.type) {
                
                    case "bool": 
                        sensorVoltage = value ? sensor.sim.data[1] : sensor.sim.data[0];
                        break;
                    //linear conversion
                    case "pressure": 
                    case "temperature":
                    case "percentage":
                    case "fuelmixture":
                        sensorVoltage = Math.round(this.convertLinar(convValue, sensor.sim.out[0], sensor.sim.out[1], sensor.sim.data[0], sensor.sim.data[1]),4);
                        break;

                }
            }
        }

        if (sensorVoltage !== null) {
            if (!this._userData) this._userData = new Map();
            this._userData.set(sensorId, sensorVoltage);
        }

    }

}

module.exports = Sensors;
