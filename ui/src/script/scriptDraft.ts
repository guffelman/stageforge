import {withSpaces} from "../luau/luau";
import type {OpenScript} from "../state/protocol";

interface Draft {
  script: OpenScript | null;
  text: string;
}

let draft: Draft = {script: null, text: ""};

export function draftOf(script: OpenScript | null) {
  if (draft.script !== script) draft = {script, text: withSpaces(script?.text ?? "")};
  return draft.text;
}

export function keepDraft(script: OpenScript, text: string) {
  draft = {script, text};
}
