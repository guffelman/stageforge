import table from "../../game/mod_actions.json";
import type {OptionValue} from "../state/protocol";
import {FLAGS} from "./flagUses";

export type ActionValue = "text" | "item" | "number" | "story" | "stage" | "scene" | "mission" | "sound";

interface ModAction {
  name: string;
  title: string;
  value: ActionValue;
}

const MOD_ACTIONS = table.actions as ModAction[];
const START_VALUES: Record<ActionValue, OptionValue> = {text: "", item: 1, number: 10, story: FLAGS[0].flag, stage: "", scene: 100, mission: 1, sound: ""};

export const ACTION_OPTIONS = MOD_ACTIONS.map(({name, title}) => ({key: name, title}));
export const STORY_OPTIONS = FLAGS.map(({flag, place, title}) => ({key: String(flag), title: `${place}: ${title}`}));

export const valueKind = (name: string) => MOD_ACTIONS.find((action) => action.name === name)?.value;

export function startValue(name: string): OptionValue {
  const kind = valueKind(name);
  return kind === undefined ? 0 : START_VALUES[kind];
}
