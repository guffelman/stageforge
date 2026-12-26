import type {LogLine} from "./protocol";

const KEPT = 5000;

export interface ShownLine extends LogLine {
  id: number;
}

export function addLines(before: ShownLine[], lines: LogLine[]): ShownLine[] {
  let id = before[before.length - 1]?.id ?? 0;
  const added = lines.flatMap((line) => line.text.split("\n").map((text) => ({...line, text, id: ++id})));
  return [...before, ...added].slice(-KEPT);
}

export const isProblem = ({level}: LogLine) => level === "warning" || level === "error";

export const isModProblem = (line: LogLine) => line.source === "mods" && isProblem(line);

export const problemCount = (count: number) => (count === 1 ? "1 problem" : `${count} problems`);
