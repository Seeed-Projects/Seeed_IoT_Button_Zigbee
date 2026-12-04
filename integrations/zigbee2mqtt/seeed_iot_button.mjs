import { presets } from "zigbee-herdsman-converters/lib/exposes";
import { bind } from "zigbee-herdsman-converters/lib/reporting";
import { hasAlreadyProcessedMessage } from "zigbee-herdsman-converters/lib/utils";

const actions = {
    commandToggle: "single",
    commandOn: "double",
    commandOnWithRecallGlobalScene: "triple",
    commandOff: "long",
};

export default {
    fingerprint: [{ modelID: "IoT_Button_Actions", manufacturerName: "Seeed Studio" }],
    model: "IoT_Button_Actions",
    vendor: "Seeed Studio",
    description: "IoT Button with single, double, triple, and long press events",
    fromZigbee: [{
        cluster: "genOnOff",
        type: Object.keys(actions),
        convert(model, msg) {
            if (msg.endpoint.ID !== 10 || hasAlreadyProcessedMessage(msg, model)) return;
            return { action: actions[msg.type] };
        },
    }],
    toZigbee: [],
    exposes: [presets.action(Object.values(actions))],
    async configure(device, coordinatorEndpoint) {
        await bind(device.getEndpoint(10), coordinatorEndpoint, ["genOnOff"]);
    },
};
