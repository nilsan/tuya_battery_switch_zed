// Zigbee2MQTT external converter for TS0041-M008-SlD:
// Tuya TS0215A SOS button (_TZ3000_nxdziqzc, board RSH-SOS05-ZIGBEE-V1.0) with this custom firmware.
// Reuses the built-in TS0041-M001-SlD definition (1 button) with the M008 model ID, and adds:
// - battery voltage (genPowerCfg batteryVoltage, reported since v1.0.07)
// - switch_actions "on_double_off" (value 3, since v1.0.09): first press On, second press within 0.5 s Off
// Not needed once TS0041-M008-SlD is added to zigbee-herdsman-converters.
import {definitions} from "zigbee-herdsman-converters/devices/slacky_diy";
import * as m from "zigbee-herdsman-converters/lib/modernExtend";

const base = definitions.find((d) => d.model === "TS0041-M001-SlD");

const isSwitchActions = (ext) => ext.exposes?.some?.((e) => typeof e === "object" && e.name === "switch_actions");

const switchActionsLookup = {off: 0, on: 1, toggle: 2, on_double_off: 3};

// zigbee-herdsman limits genOnOffSwitchCfg.switchActions to 0..2 (ZCL spec), both when writing by
// name and when parsing read responses. Write it by attribute ID (0x0010, enum8) to skip that check.
// A read of value 3 is dropped by herdsman, so the state shown is the last value set here.
const switchActions = (() => {
    const ext = m.enumLookup({
        name: "switch_actions",
        endpointName: "1",
        lookup: switchActionsLookup,
        cluster: "genOnOffSwitchCfg",
        attribute: "switchActions",
        description: "Actions switch (on_double_off: press On, double press Off)",
        reporting: false,
    });
    ext.toZigbee = [
        {
            key: ["switch_actions"],
            convertSet: async (entity, key, value, meta) => {
                const raw = switchActionsLookup[value];
                if (raw === undefined) throw new Error(`switch_actions: unknown value '${value}'`);
                const endpoint = meta.device.getEndpoint(1);
                await endpoint.write("genOnOffSwitchCfg", {16: {value: raw, type: 0x30}});
                return {state: {[key]: value}};
            },
            convertGet: async (entity, key, meta) => {
                await meta.device.getEndpoint(1).read("genOnOffSwitchCfg", ["switchActions"]);
            },
        },
    ];
    return ext;
})();

export default {
    ...base,
    fingerprint: [{modelID: "TS0041-M008-SlD", manufacturerName: "Slacky-DIY"}],
    model: "TS0041-M008-SlD",
    description: "Tuya TS0215A SOS button with custom firmware (1 button)",
    whiteLabel: undefined,
    extend: [
        ...base.extend.filter((ext) => !isSwitchActions(ext)),
        switchActions,
        m.battery({percentage: false, voltage: true, voltageReporting: false}),
    ],
};
