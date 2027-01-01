import ownItems from "../../game/own_items.json";
import type {CastMember, CreatureProblem, Cutscene, ListedObject, Mission, ModClash, ModItem, ModMenu, OptionValue, OwnEffect, ProjectFiles, ScriptFile, Talk, TalkStep, Water} from "../state/protocol";
import type {ScriptError} from "../state/scriptErrors";
import {itemPlace} from "./content/modItems";
import {effectPlace, isOwnEffect} from "./effects";
import {objectTitle, scriptTitle, stageTitle} from "./names";
import {awaitedSwitch, readSetting, settingsOf, triggeredSwitch} from "./settings";
import {isGameSound, OWN_SOUND} from "./soundEffects";
import {cutscenePlace, FIRST_CUTSCENE, memberFor} from "./story/cutscenes";
import {missionPlace} from "./story/missions";
import {FIRST_TALK, NO_TALK, talkPlace} from "./story/talks";

export interface Problem {
  title: string;
  text: string;
  place?: string;
  object?: number;
  script?: ScriptFile;
}

export interface Work {
  talks: Talk[];
  cutscenes: Cutscene[];
  members: CastMember[];
  missions: Mission[];
  effects: OwnEffect[];
  items: ModItem[];
  menu: ModMenu;
  files: ProjectFiles;
  clashes: ModClash[];
  waters: Water[];
  creatures: CreatureProblem[];
  unbuilt: string[];
  errors: ScriptError[];
  own: string[];
  known: string[];
  sounds: string[];
  stage: string;
  objects: ListedObject[];
}

interface Act {
  title: string;
  place: string;
  action: string;
  value: OptionValue;
}

const MISSION_DONE = 255;
const LAST_CUTSCENE = 199;
const NAMED_CLASHES = 3;
const SWITCH_BANKS = 8;
const DEEP_ENOUGH_TO_NOTICE = 70;
const ownNumbers = new Set(ownItems.numbers);

const hasNumber = (list: {number: number}[], number: OptionValue) => list.some((one) => one.number === number);
const itemIsGone = (items: ModItem[], value: OptionValue) => ownNumbers.has(Number(value)) && !hasNumber(items, value);

function actsOf({menu, items, missions}: Work): Act[] {
  return [
    ...menu.pieces.flatMap(({kind, text, action = "", value = ""}) =>
      kind === "button" ? [{title: `Menu button ${text}`, place: "menu", action, value}] : [],
    ),
    ...items.flatMap(({name, number, action, value, used}) => [
      {title: name, place: itemPlace(number), action, value},
      {title: name, place: itemPlace(number), ...used},
    ]),
    ...missions.flatMap(({name, number, steps}) =>
      steps.map(({reward}, at) => ({title: `${name}, step ${at + 1}`, place: missionPlace(number), ...reward})),
    ),
  ];
}

const allSteps = (steps: TalkStep[]): TalkStep[] =>
  steps.flatMap((step) => [step, ...(step.answers ?? []).flatMap((answer) => allSteps(answer.steps))]);

const GONE: Record<string, (work: Work, value: OptionValue) => string | false> = {
  play_scene: ({cutscenes}, value) => !hasNumber(cutscenes, value) && "Plays a cutscene that is gone",
  start_mission: ({missions}, value) => !hasNumber(missions, value) && "Starts a mission that is gone",
  give_item: ({items}, value) => itemIsGone(items, value) && "Gives an item that is gone",
  play_sound: ({sounds}, value) => !isGameSound(value) && !sounds.includes(`${OWN_SOUND}${value}`) && "Plays a sound that is gone",
  go: ({known}, value) => !known.includes(String(value)) && "Goes to a stage that is gone",
};

const actProblems = (work: Work): Problem[] =>
  actsOf(work).flatMap(({title, place, action, value}) => {
    const text = GONE[action]?.(work, value);
    return text ? [{title, place, text}] : [];
  });

function stepProblem({talks, missions, items}: Work, {kind, name, text = "", value = 0, count = 0}: TalkStep): string | false {
  if (kind === "say") return text.trim() === "" && "Says nothing in one of its steps";
  if (kind === "go") return !talks.some((talk) => talk.name === name) && "Goes on with a conversation that is gone";
  if (name === "mission") {
    const mission = missions.find(({number}) => number === value);
    if (mission === undefined) return "Uses a mission that is gone";
    return count > mission.steps.length && count !== MISSION_DONE && `Uses step ${count} of ${mission.name}, which is gone`;
  }
  return (name === "item" || name === "give_item") && itemIsGone(items, value) && "Uses an item that is gone";
}

const talkProblems = (work: Work): Problem[] =>
  work.talks.flatMap((talk) => {
    const texts = allSteps(talk.steps).flatMap((step) => stepProblem(work, step) || []);
    return [...new Set(texts)].map((text) => ({title: talk.name, text, place: talkPlace(talk.number)}));
  });

function startedMissions(work: Work): Set<OptionValue> {
  const inTalks = work.talks.flatMap(({steps}) => allSteps(steps)).filter(({kind, name}) => kind === "do" && name === "mission");
  const inActs = actsOf(work).filter(({action}) => action === "start_mission");
  return new Set([...inTalks, ...inActs].map(({value = 0}) => value));
}

function missionProblems(work: Work): Problem[] {
  const started = startedMissions(work);
  return work.missions.flatMap(({name, number, steps}) => {
    const texts = steps.flatMap(({goal, text, value, stage}, at) => {
      const step = `Step ${at + 1}`;
      const wanted = goal === "stage" ? String(value) : stage;
      return [
        text === "" && `${step} tells the player nothing`,
        goal === "item" && itemIsGone(work.items, value) && `${step} waits for an item that is gone`,
        (goal === "stage" || goal === "switch") && !work.known.includes(wanted) && `${step} waits for a stage that is gone`,
      ].filter((found) => found !== false);
    });
    if (!started.has(number)) texts.push("Nothing starts it, unless one of your scripts does");
    return texts.map((text) => ({title: name, text, place: missionPlace(number)}));
  });
}

const cutsceneProblems = ({cutscenes, members, known, stage: open}: Work): Problem[] =>
  cutscenes.flatMap(({name, number, stage, shots, next}) =>
    [
      shots.length === 0 && "Has no shots",
      !known.includes(stage) && "Belongs to a stage that is gone",
      next !== undefined && !known.includes(next.stage) && "Goes on in a stage that is gone",
      stage === open &&
        shots.some(({cast = []}) => cast.some((part) => memberFor(members, part) === undefined)) &&
        "Has someone acting who is gone from the stage",
    ].flatMap((text) => (text === false ? [] : [{title: name, text, place: cutscenePlace(number)}])),
  );

const itemProblems = ({items, files}: Work): Problem[] =>
  items.flatMap(({name, number, model, picture}) =>
    [model, picture]
      .filter((path) => typeof path === "string" && path !== "" && files.assets.every((asset) => asset.path !== path))
      .map((path) => ({title: name, text: `Needs ${path}, which is not in the project`, place: itemPlace(number)})),
  );

const effectProblems = ({effects, files}: Work): Problem[] =>
  effects
    .filter(({picture}) => picture !== "" && files.assets.every(({path}) => path !== picture))
    .map(({name, number, picture}) => ({title: name, text: `Needs ${picture}, which is not in the project`, place: effectPlace(number)}));

function settingProblem({talks, cutscenes, effects, items, stage}: Work, kind: string, value: number): string | false {
  switch (kind) {
    case "talk":
      return value >= FIRST_TALK && value !== NO_TALK && !hasNumber(talks, value) && "Says a conversation that is gone";
    case "event": {
      const isOwn = value >= FIRST_CUTSCENE && value <= LAST_CUTSCENE;
      return isOwn && !cutscenes.some((scene) => scene.number === value && scene.stage === stage) && "Starts a cutscene that is gone";
    }
    case "effect":
      return isOwnEffect(value) && !hasNumber(effects, value) && "Plays an effect that is gone";
    case "item":
      return itemIsGone(items, value) && "Holds an item that is gone";
    default:
      return false;
  }
}

function switchesOn({objects, cutscenes, talks, stage}: Work): Set<number> {
  const shots = cutscenes.filter((scene) => scene.stage === stage).flatMap((scene) => scene.shots);
  const steps = talks.flatMap((talk) => allSteps(talk.steps)).filter(({name}) => name === "switch_on");
  return new Set([
    ...objects.flatMap((object) => triggeredSwitch(object) ?? []),
    ...objects.flatMap((object) => object.scriptSwitches),
    ...shots.flatMap((shot) => shot.switch ?? []),
    ...steps.map(({value = 0}) => value),
  ]);
}

const opensWithKey = (object: ListedObject) =>
  settingsOf(object.name).some((setting) => setting.label === "Key" && readSetting(setting, object) === 1);

function objectProblems(work: Work): Problem[] {
  const {objects, stage, known} = work;
  if (!work.own.includes(stage)) return [];
  const on = switchesOn(work);
  const chests = new Map<number, number>();
  return objects
    .filter(({live}) => !live)
    .flatMap((object) => {
      const values = settingsOf(object.name).map((setting) => ({kind: setting.kind, value: readSetting(setting, object)}));
      const texts = values.flatMap(({kind, value}) => settingProblem(work, kind, value) || []);
      const awaited = awaitedSwitch(object);
      if (awaited !== null && !on.has(awaited) && !opensWithKey(object)) texts.push(`Waits for switch ${awaited}, which nothing here turns on`);
      if (object.exit !== null && !known.includes(object.exit.stage)) texts.push("Leads to a stage that is gone");
      const chest = values.find(({kind}) => kind === "chest")?.value;
      if (chest !== undefined) {
        if (chests.has(chest)) texts.push(`Shares chest number ${chest} with another chest, so both open together`);
        chests.set(chest, object.id);
      }
      return texts.map((text) => ({title: objectTitle(object), text, object: object.id}));
    });
}

const arrivalProblems = ({own, stage, objects}: Work): Problem[] =>
  own.includes(stage) && objects.every(({arrival}) => arrival === null)
    ? [{title: stageTitle(stage), text: "Has no arrival point, so nobody can enter it"}]
    : [];

const waterProblems = ({waters, objects}: Work): Problem[] =>
  waters.flatMap(({object, deepest, canSwim, hasWayOut}) => {
    const water = objects.find(({id}) => id === object);
    if (water === undefined || deepest < DEEP_ENOUGH_TO_NOTICE) return [];
    return [
      !canSwim && `Is ${Math.round(deepest)} deep. Link wades here, he swims when it is deeper than 140`,
      canSwim && !hasWayOut && "Has no edge low enough to climb out. Keep one at most 37 above the water",
    ].flatMap((text) => (text === false ? [] : [{title: objectTitle(water), text, object}]));
  });

const creatureProblems = ({creatures, objects}: Work): Problem[] =>
  creatures.flatMap(({object, text}) => {
    const creature = objects.find(({id}) => id === object);
    return creature === undefined ? [] : [{title: objectTitle(creature), text, object}];
  });

const stageProblems = ({unbuilt, stage}: Work): Problem[] => unbuilt.map((text) => ({title: stageTitle(stage), text}));

const bankProblems = ({own}: Work): Problem[] =>
  own.length > SWITCH_BANKS
    ? [{title: "Many stages", text: `The game keeps switches and chests for ${SWITCH_BANKS} own stages, so some of these ${own.length} share theirs`}]
    : [];

const shaderProblems = ({files}: Work): Problem[] =>
  files.shaders.flatMap(({name, on, problem}) => (on && problem !== "" ? [{title: name, text: `Does not work: ${problem.split("\n")[0]}`, place: "script"}] : []));

const scriptProblems = ({errors}: Work): Problem[] =>
  errors.map(({stage, name, line, text}) => ({
    title: scriptTitle({stage, name}),
    text: line === null ? text : `Line ${line}: ${text}`,
    place: "script",
    script: {stage, name},
  }));

const clashProblems = ({clashes}: Work): Problem[] =>
  clashes.map(({first, second, shared}) => {
    const more = shared.length > NAMED_CLASHES ? ` and ${shared.length - NAMED_CLASHES} more` : "";
    return {title: `${first} and ${second}`, text: `Both change ${shared.slice(0, NAMED_CLASHES).join(", ")}${more}`};
  });

const CHECKS = [scriptProblems, arrivalProblems, objectProblems, waterProblems, creatureProblems, stageProblems, bankProblems, talkProblems, cutsceneProblems, missionProblems, itemProblems, effectProblems, actProblems, shaderProblems, clashProblems];

export const findProblems = (work: Work): Problem[] => CHECKS.flatMap((check) => check(work));
