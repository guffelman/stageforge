import table from "../../../game/missions.json";
import {freeName, nameOf} from "../../luau/scriptNames";
import type {Actor, Mission, MissionStep, OptionValue} from "../../state/protocol";
import {groupOf} from "../groups";
import {STORY_OPTIONS} from "../modActions";
import {actorTitle} from "../names";
import type {MissionGoal} from "../kinds";

export const MISSIONS = "missions";
export const missionPlace = (number: number) => `${MISSIONS}/${number}`;

export type GoalValue = "item" | "number" | "enemy" | "stage" | "switch" | "story";

interface Goal {
  name: MissionGoal;
  title: string;
  value?: GoalValue;
  note?: string;
}

const NOT_STARTED = 0;
const DONE = 255;
const START_VALUES: Record<GoalValue, OptionValue> = {
  item: 1,
  number: 50,
  enemy: "E_oc",
  stage: "",
  switch: 0,
  story: Number(STORY_OPTIONS[0].key),
};

export const GOALS = table.goals as Goal[];

export function newMissionStep(goal: Goal, stage: string): MissionStep {
  const value = goal.value === undefined ? 0 : START_VALUES[goal.value];
  return {text: "", goal: goal.name, value: goal.value === "stage" ? stage : value, count: 1, stage, reward: {action: "", value: 0}};
}

export function newMission(missions: Mission[], name: string, stage: string): Mission | null {
  const number = Array.from({length: table.most}, (_, at) => at + 1).find((free) => missions.every((mission) => mission.number !== free));
  if (number === undefined) return null;
  const keys = missions.map(({key}) => key);
  return {name, key: freeName(keys, nameOf(name, "mission")), number, steps: [newMissionStep(GOALS[0], stage)]};
}

export const stepOptions = (mission: Mission | undefined) => [
  {key: String(NOT_STARTED), title: "Not started"},
  ...(mission?.steps ?? []).map(({text}, at) => ({key: String(at + 1), title: `Step ${at + 1}`, note: text})),
  {key: String(DONE), title: "Finished"},
];

export const enemyOptions = (actors: Actor[]) =>
  actors
    .filter(({name, kind}) => ["enemies", "bosses"].includes(groupOf(name, kind)))
    .map(({name}) => ({key: name, title: actorTitle(name), note: name}))
    .sort((a, b) => a.title.localeCompare(b.title));
