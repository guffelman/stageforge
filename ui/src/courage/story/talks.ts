import table from "../../../game/talk.json";
import type {ListedObject, Talk, TalkKind, TalkStep} from "../../state/protocol";
import {readSetting, settingsOf} from "../settings";

export const TALKS = "talks";
export const NO_TALK = 0xffff;
export const FIRST_TALK = 2500;

export type ValueKind = "story" | "switch" | "item" | "number" | "mission";

interface Rule {
  name: string;
  title: string;
  value?: ValueKind;
}

export const CHECKS = table.checks as Rule[];
export const ACTIONS = table.actions as Rule[];
export const WORDS = table.words.map(({name, title}) => ({key: name, title, note: `{${name}}`}));

export const WINDOWS = [
  {key: 0, title: "Speech"},
  {key: 2, title: "Wooden sign"},
  {key: 6, title: "Stone sign"},
];

const NEW_STEPS: Record<TalkKind, TalkStep> = {
  say: {kind: "say", text: ""},
  ask: {kind: "ask", text: "", answers: [{text: "Yes", steps: []}, {text: "No", steps: []}]},
  check: {kind: "check", name: "flag", value: 0, answers: [{steps: []}, {steps: []}]},
  do: {kind: "do", name: "give_rupees", value: 10, count: 0},
  go: {kind: "go", name: ""},
};

export const newStep = (kind: TalkKind, talk: string): TalkStep => (kind === "go" ? {kind, name: talk} : NEW_STEPS[kind]);

export const talkPlace = (number: number) => `${TALKS}/${number}`;

export function newTalk(talks: Talk[], name?: string): Talk {
  const number = Math.max(FIRST_TALK - 1, ...talks.map((talk) => talk.number)) + 1;
  return {name: name ?? `Conversation ${number - FIRST_TALK + 1}`, number, window: 0, steps: [NEW_STEPS.say]};
}

export const talkTitle = (talks: Talk[], number: number) => {
  if (number === NO_TALK) return "Nothing";
  return talks.find((talk) => talk.number === number)?.name ?? `Conversation ${number} of the game`;
};

export const saysTalk = (object: ListedObject, number: number) =>
  settingsOf(object.name).some((setting) => setting.kind === "talk" && readSetting(setting, object) === number);
