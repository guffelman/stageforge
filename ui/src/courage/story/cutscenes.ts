import table from "../../../game/talk.json";
import type {CastMember, CastPart, Cutscene, LinkPose, ListedObject, Move} from "../../state/protocol";
import {readSetting, settingsOf} from "../settings";

export const CUTSCENES = "cutscenes";
export const cutscenePlace = (number: number) => `${CUTSCENES}/${number}`;

export const FIRST_CUTSCENE = 100;
const MOST_CUTSCENES = 100;

export const MOVES: {key: Move; title: string}[] = [
  {key: "stand", title: "Stands"},
  {key: "walk", title: "Walks"},
  {key: "run", title: "Runs"},
  {key: "place", title: "Appears"},
  {key: "hide", title: "Hidden"},
];
export const POSES: {key: LinkPose | "stand"; title: string}[] = [
  {key: "stand", title: "At ease"},
  {key: "surprise", title: "Surprised"},
  {key: "look_around", title: "Looks around"},
  {key: "look_up", title: "Looks up"},
  {key: "nod", title: "Nods"},
  {key: "crouch", title: "Reaches down"},
  {key: "gape", title: "Stares with his mouth open"},
  {key: "turn", title: "Turns"},
];
export const isPose = (move: Move) => MOVES.every(({key}) => key !== move);
export const needsSpot = (move: Move) => move === "walk" || move === "run" || move === "place";

export const memberFor = (members: CastMember[], {actor, home}: CastPart) =>
  members.find((one) => one.actor === actor && one.home.every((value, axis) => value === home[axis]));

export function freeCutscene(scenes: Cutscene[]): number | undefined {
  return Array.from({length: MOST_CUTSCENES}, (_, at) => FIRST_CUTSCENE + at).find((number) =>
    scenes.every((scene) => scene.number !== number),
  );
}

export const startsScene = (object: ListedObject, number: number) =>
  settingsOf(object.name).some((setting) => setting.kind === "event" && readSetting(setting, object) === number);

const SPOKEN: Record<string, string> = {player: "Link", horse: "Epona"};
const words = new Set(table.words.map(({name}) => name));

export const plainText = (text: string) =>
  text.replace(/\{(\w+)\}/g, (whole, name: string) => (words.has(name) ? (SPOKEN[name] ?? "") : whole));
