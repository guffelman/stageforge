import type {ListedObject} from "../state/protocol";
import type {StageBit} from "./kinds";
import {readSetting, settingsOf, unsetOf} from "./settings";

const SWITCHED: Record<string, boolean> = {"Appears with switch": true, "Stays gone once switch is on": false};
const LAST_KEPT = {chest: 64, taken: 128, switch: 192} as const;

export function bitsOf(object: ListedObject): StageBit[] {
  return settingsOf(object.name).flatMap((setting): StageBit[] => {
    const {kind, label} = setting;
    const number = readSetting(setting, object);
    if (kind !== "chest" && kind !== "taken" && !(kind === "switch" && label in SWITCHED)) return [];
    if (number >= LAST_KEPT[kind] || (kind !== "chest" && number === unsetOf(setting))) return [];
    return [{kind, number, on: kind === "switch" && SWITCHED[label] === true}];
  });
}

export const isCheck = ({name}: ListedObject) =>
  settingsOf(name).some(({kind, label}) => kind === "chest" || kind === "taken" || label in SWITCHED);
