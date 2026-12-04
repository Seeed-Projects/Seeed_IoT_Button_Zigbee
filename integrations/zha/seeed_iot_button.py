"""Expose Seeed IoT Button actions in ZHA."""

from zigpy.zcl import ClusterType
from zigpy.zcl.clusters.general import OnOff

from zhaquirks.builder import ButtonEvent, ButtonEventType, QuirkBuilder
from zhaquirks.const import (
    BUTTON,
    CLUSTER_ID,
    COMMAND,
    COMMAND_OFF,
    COMMAND_ON,
    COMMAND_TOGGLE,
    DOUBLE_PRESS,
    ENDPOINT_ID,
    LONG_RELEASE,
    SHORT_PRESS,
    TRIPLE_PRESS,
)

TRIGGERS = {
    (SHORT_PRESS, BUTTON): {ENDPOINT_ID: 10, CLUSTER_ID: OnOff.cluster_id, COMMAND: COMMAND_TOGGLE},
    (DOUBLE_PRESS, BUTTON): {ENDPOINT_ID: 10, CLUSTER_ID: OnOff.cluster_id, COMMAND: COMMAND_ON},
    (TRIPLE_PRESS, BUTTON): {
        ENDPOINT_ID: 10,
        CLUSTER_ID: OnOff.cluster_id,
        COMMAND: OnOff.ServerCommandDefs.on_with_recall_global_scene.name,
    },
    (LONG_RELEASE, BUTTON): {ENDPOINT_ID: 10, CLUSTER_ID: OnOff.cluster_id, COMMAND: COMMAND_OFF},
}

(
    QuirkBuilder("Seeed Studio", "IoT_Button_Actions")
    .device_automation_triggers(TRIGGERS)
    .button_event(
        events=[
            ButtonEvent(event_type=ButtonEventType.SINGLE_PRESS, trigger=(SHORT_PRESS, BUTTON)),
            ButtonEvent(event_type=ButtonEventType.MULTI_PRESS, trigger=(DOUBLE_PRESS, BUTTON), press_count=2),
            ButtonEvent(event_type=ButtonEventType.MULTI_PRESS, trigger=(TRIPLE_PRESS, BUTTON), press_count=3),
            ButtonEvent(event_type=ButtonEventType.LONG_PRESS_END, trigger=(LONG_RELEASE, BUTTON)),
        ],
        cluster_id=OnOff.cluster_id,
        cluster_type=ClusterType.Client,
        endpoint_id=10,
        unique_id_suffix="button",
        translation_key="button",
        fallback_name="Button",
    )
    .add_to_registry()
)
