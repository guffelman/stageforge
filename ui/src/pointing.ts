import {useEffect} from "react";
import type {Aim, Pointed} from "luauflow/editor";

import {openPanel, openWorkspace, workspaceNow} from "./layouts";
import type {ListedObject, Send, Triple} from "./protocol";
import {forgetPointed, setPointing, useLatest} from "./store";
import type {WorkspaceKey} from "./workspaces";

export interface Pointing {
  aim: Aim;
  script: string;
  workspace: WorkspaceKey;
  told: string;
  pointed: Pointed | null;
}

export const POINT_AT: Record<string, string> = {
  creature: "Click one in the world",
  arrival: "Click an arrival or an exit",
  place: "Click a way out, or this place",
  spot: "Click a spot in the world",
};
const TOLD: Record<string, string> = {
  creature: "That is not a character. Click a character or an object",
  arrival: "Link cannot arrive there. Click an arrival point or a way out",
};

const luaText = (words: string) => `"${words}"`;
const arrivalCode = (stage: string, room: number, point: number) => `{ stage = ${luaText(stage)}, room = ${room}, point = ${point} }`;
export const spotCode = (point: Triple) => {
  const [x, y, z] = point.map(Math.round);
  return `{ x = ${x}, y = ${y}, z = ${z} }`;
};

function codeFor(kind: string, stage: string, point: Triple, object?: ListedObject): string | undefined {
  switch (kind) {
    case "spot": return spotCode(point);
    case "place": return luaText(object?.exit?.stage ?? stage);
    case "creature": return object?.kind === "actor" ? luaText(object.name) : undefined;
    case "arrival": {
      if (object?.exit) return arrivalCode(object.exit.stage, object.exit.room, object.exit.spawn);
      return object === undefined || object.arrival === null ? undefined : arrivalCode(stage, object.room ?? 0, object.arrival);
    }
    default: return undefined;
  }
}

export function startPointing(aim: Aim, script: string, send: Send) {
  forgetPointed();
  setPointing({aim, script, workspace: workspaceNow(), told: "", pointed: null});
  openWorkspace("world");
  openPanel("view");
  send({type: "mode", mode: "point"});
}

export function endPointing(pointing: Pointing, code: string | null, send: Send) {
  send({type: "mode", mode: "edit"});
  setPointing({...pointing, pointed: {aim: pointing.aim, code}});
  openWorkspace(pointing.workspace);
  openPanel("script");
}

export function usePointing(send: Send) {
  const pointing = useLatest("pointing");
  const answer = useLatest("worldPointed");
  const {stage, objects} = useLatest("scene");
  useEffect(() => {
    if (pointing === null || pointing.pointed !== null || answer.point === null) return;
    const code = codeFor(pointing.aim.kind, stage, answer.point, objects.find(({id}) => id === answer.object));
    if (code === undefined) setPointing({...pointing, told: TOLD[pointing.aim.kind] ?? ""});
    else endPointing(pointing, code, send);
  }, [answer]);
}
