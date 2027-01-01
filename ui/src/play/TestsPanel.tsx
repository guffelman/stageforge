import {useState} from "react";

import Empty from "../controls/Empty";
import Icon from "../controls/Icon";
import List from "../controls/List";
import NameButton from "../controls/NameButton";
import type {PanelProps} from "../controls/panel";
import {fileTitle, testTitle} from "../courage";
import type {Send, SuiteTest} from "../state/protocol";
import {placedProblem} from "../state/scriptErrors";
import {useLatest} from "../state/store";
import TestPhotos from "./TestPhotos";
import {TEST_MARKS} from "./TestResults";
import {scriptOf, useSuite} from "./tests";

export const TESTS_TAB = "tests";

const HEAD = 36;
const DETAILS = 340;

const keyOf = ({file, name}: SuiteTest) => `${file} ${name}`;

function problemText(problem: string) {
  const {line, text} = placedProblem(problem);
  return line === null ? text : `Line ${line}: ${text}`;
}

function Details({test, height, canRun, send}: {test: SuiteTest; height: number; canRun: boolean; send: Send}) {
  const {file, name, problem, said, seconds} = test;
  return (
    <div className="test-details" style={{width: DETAILS, height}}>
      <span className="strong">{testTitle(name)}</span>
      <span className="quiet">{seconds > 0 ? `${file}, ${seconds.toFixed(1)} s` : file}</span>
      <div className="test-buttons">
        <button className="action" disabled={!canRun} onClick={() => send({type: "runSuite", file, name})}>Run</button>
        <button className="action" disabled={!canRun} onClick={() => send({type: "runSuite", file, name: ""})}>Run its file</button>
        <button className="action" onClick={() => send({type: "openScript", ...scriptOf(file)})}>Open</button>
      </div>
      {problem !== "" && <span className="failure">{problemText(problem)}</span>}
      {said !== "" && <span className="test-said">{said}</span>}
      <TestPhotos test={test} />
    </div>
  );
}

export default function TestsPanel({height, send}: PanelProps) {
  const tests = useSuite();
  const {running} = useLatest("suite");
  const {connected, recording} = useLatest("live");
  const [chosen, setChosen] = useState("");
  const count = (state: SuiteTest["state"]) => tests.filter((test) => test.state === state).length;
  const shown = tests.find((test) => keyOf(test) === chosen) ?? tests.find(({state}) => state === "failed") ?? tests.find(({state}) => state !== "waiting") ?? tests[0];
  const canRun = connected && !running;
  return (
    <div className="column" style={{height}}>
      <div className="panel-bar">
        <button className="action" disabled={!canRun || tests.length === 0} onClick={() => send({type: "runSuite", file: "", name: ""})}>Run all</button>
        <button className="action" disabled={!running} onClick={() => send({type: "stopSuite"})}>Stop</button>
        <NameButton icon="add" title="New test" hint="Name" onName={(title) => send({type: "newTest", title})} />
        <button className="action" disabled={!recording && !canRun} onClick={() => send({type: "recordTest", on: !recording})}>{recording ? "Stop recording" : "Record"}</button>
        <span className="quiet">{connected ? `${count("passed")} passed, ${count("failed")} failed, ${tests.length} in all` : "Press Play to run them in the game"}</span>
      </div>
      {shown === undefined ? (
        <Empty icon="check" text="Write tests that play the game for you: walk, fight, open doors, and check what happens" height={height - HEAD} />
      ) : (
        <div className="test-page">
          <div className="grow">
            <List items={tests} height={height - HEAD} keyOf={keyOf}>
              {(test) => (
                <div className={test === shown ? "line problem-line chosen" : "line problem-line"} onClick={() => setChosen(keyOf(test))}>
                  <Icon name={TEST_MARKS[test.state].icon} size={12} color={TEST_MARKS[test.state].color} />
                  <span className="strong">{fileTitle(scriptOf(test.file).name)}</span>
                  <span className="line-name">{testTitle(test.name)}</span>
                </div>
              )}
            </List>
          </div>
          <Details test={shown} height={height - HEAD} canRun={canRun} send={send} />
        </div>
      )}
    </div>
  );
}
