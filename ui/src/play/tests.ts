import type {Command, ScriptFile, SuiteTest, TestState} from "../state/protocol";
import {useLatest} from "../state/store";

export interface TestResult {
  name: string;
  state: TestState;
}

export interface Placed {
  line: number | null;
  text: string;
}

export function placedProblem(text: string): Placed {
  const [, line, problem] = /"?\]:(\d+): (.*)$/.exec(text) ?? [];
  return line === undefined || problem === undefined ? {line: null, text} : {line: Number(line), text: problem};
}

const stateOf = (problem: string | undefined) => {
  if (problem === undefined) return "waiting";
  return problem === "" ? "passed" : "failed";
};

const isTestFolder = (stage: string) => stage === "tests" || stage.endsWith("/tests");
const fileOf = ({stage, name}: ScriptFile) => `${stage}/${name}`;

const failureOf = (name: string, problem: string): Placed => {
  const placed = placedProblem(problem);
  return {...placed, text: `${name}: ${placed.text}`};
};

export const runOf = (script: ScriptFile, names: string[]): Command =>
  isTestFolder(script.stage) ? {type: "runSuite", file: fileOf(script), name: ""} : {type: "runTests", script: script.name, names};

export function useTests(script: ScriptFile | null) {
  const suite = useSuite();
  const {scripts} = useLatest("files");
  const {run} = useLatest("tests");
  const {stage} = useLatest("live");
  const own = script === null ? undefined : scripts.find((one) => one.stage === script.stage && one.name === script.name);
  const names = own?.tests ?? [];
  if (own !== undefined && isTestFolder(own.stage)) {
    const tests = suite.filter(({file}) => file === fileOf(own));
    const results = tests.some(({state}) => state !== "waiting") ? tests : [];
    return {names, results, failures: tests.filter(({problem}) => problem !== "").map(({name, problem}) => failureOf(name, problem))};
  }
  const isHere = own !== undefined && (own.stage === "" || own.stage === stage);
  const found = new Map(isHere && run?.script === own.name ? run.results.map(({name, problem}) => [name, problem]) : []);
  const isRunning = isHere && run !== null && run.script === own.name && !run.done;
  const results: TestResult[] = found.size > 0 || isRunning ? names.map((name) => ({name, state: stateOf(found.get(name))})) : [];
  const failures = [...found].filter(([, problem]) => problem !== "").map(([name, problem]) => failureOf(name, problem));
  return {names, results, failures};
}

export function useSuite(): SuiteTest[] {
  const {scripts} = useLatest("files");
  const {tests} = useLatest("suite");
  const known = new Map(tests.map((test) => [`${test.file} ${test.name}`, test]));
  return scripts
    .filter(({stage}) => isTestFolder(stage))
    .flatMap((script) =>
      script.tests.map((name) => {
        const file = fileOf(script);
        return known.get(`${file} ${name}`) ?? {file, name, state: "waiting", problem: "", said: "", seconds: 0};
      }),
    );
}

export function scriptOf(file: string) {
  const split = file.lastIndexOf("/");
  return {stage: file.slice(0, split), name: file.slice(split + 1)};
}
