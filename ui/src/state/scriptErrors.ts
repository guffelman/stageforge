import type {ListedScript, LogLine, ScriptFile} from "./protocol";

export interface Placed {
  line: number | null;
  text: string;
}

export interface ScriptError extends ScriptFile, Placed {}

export function placedProblem(text: string): Placed {
  const [, line, problem] = /"?\]:(\d+): (.*)$/.exec(text) ?? [];
  return line === undefined || problem === undefined ? {line: null, text} : {line: Number(line), text: problem};
}

export const isSameScript = (one: ScriptFile, other: ScriptFile) => one.stage === other.stage && one.name === other.name;

const isOf = (error: ScriptError, other: ScriptError) => isSameScript(error, other) && error.line === other.line && error.text === other.text;

function errorIn({source, level, text}: LogLine, scripts: ListedScript[], playing: string): ScriptError | null {
  if (source !== "mods" || level !== "error") return null;
  const failed = scripts.find(({stage, name}) => text.includes(`.${stage === "" ? "actors" : stage}.${name}"]:`));
  if (failed !== undefined) return {stage: failed.stage, name: failed.name, ...placedProblem(text)};
  const running = scripts.find(({stage, name}) => (stage === "" || stage === playing) && text.startsWith(`${name}:`));
  return running === undefined ? null : {stage: running.stage, name: running.name, line: null, text: placedProblem(text).text};
}

export const addErrors = (before: ScriptError[], lines: LogLine[], scripts: ListedScript[], playing: string) =>
  lines.reduce((errors, line) => {
    const error = errorIn(line, scripts, playing);
    return error === null || errors.some((other) => isOf(error, other)) ? errors : [...errors, error];
  }, before);

export function isChanged(error: ScriptError, before: ListedScript[], after: ListedScript[]) {
  const changedIn = (scripts: ListedScript[]) => scripts.find((script) => isSameScript(script, error))?.changed;
  return changedIn(before) !== changedIn(after);
}
