import {useEffect, useMemo, useRef, useState} from "react";
import {type Aim, FlowEditor, packOf, useFlowHost, useSimple} from "luauflow/editor";

import Empty from "../controls/Empty";
import Icon, {COLORS} from "../controls/Icon";
import type {PanelProps} from "../controls/panel";
import SureButton from "../controls/SureButton";
import {endOf, type Entry, firstBodyEnd, insertEntry, type Role, SCRIPTS, scriptTitle, shaderTitle, useOwnNames} from "../courage";
import {usesTabs, withSpaces, withTabs} from "../luau/luau";
import TestResults from "../play/TestResults";
import {placedProblem, runOf, useTests, type Placed} from "../play/tests";
import {useFlowRun} from "../play/useFlowRun";
import {usePlaceWord} from "../stage/placeWord";
import type {ShownLine} from "../state/log";
import type {ScriptFile, ShaderFile} from "../state/protocol";
import {offerFlow, setPointing, setShowsFlow, useGoTo, useLatest} from "../state/store";
import CodeField, {type Caret} from "./CodeField";
import {POINT_AT, startPointing} from "./pointing";
import Reference from "./Reference";
import {draftOf, keepDraft} from "./scriptDraft";

const HEAD = 36;
const PROBLEM = 26;
const TESTS = 30;
const REFERENCE = 360;
const LEAST_CODE = 320;
const ROOM_FOR_BOTH = 800;

function problemOf(lines: ShownLine[], {stage, name}: ScriptFile, after: number) {
  const place = `.${stage === "" ? "actors" : stage}.${name}`;
  const found = lines.find(({id, level, text}) => id > after && level === "error" && text.includes(place));
  return found === undefined ? null : placedProblem(found.text);
}

function shaderProblem(shaders: ShaderFile[], name: string) {
  const problem = shaders.find((shader) => shader.name === name)?.problem ?? "";
  const [, line, text] = /^line (\d+): (.*)$/.exec(problem) ?? [];
  return problem === "" ? null : {line: line === undefined ? null : Number(line), text: text ?? problem};
}

const problemText = ({line, text}: Placed) => (line === null ? text : `Line ${line}: ${text}`);

function asWritten(shown: string, saved: string) {
  if (shown === withSpaces(saved)) return saved;
  return usesTabs(saved) ? withTabs(shown) : shown;
}

function roleOf({stage, name}: ScriptFile): Role {
  if (stage === "uses") return "use";
  return name === "stage" ? "stage" : "actor";
}

export default function ScriptPanel({width, height, send}: PanelProps) {
  const {script} = useLatest("script");
  const {shaders} = useLatest("files");
  const {scriptUnsaved: unsaved} = useLatest("state");
  const log = useLatest("log");
  const {connected} = useLatest("live");
  const {actors} = useLatest("actors");
  const {stage} = useLatest("scene");
  const {one} = usePlaceWord();
  const goTo = useGoTo();
  const {problems} = useLatest("scriptProblems");
  const {hints} = useLatest("scriptHints");
  const {names: tests, results, failures} = useTests(script);
  const [text, setText] = useState(() => draftOf(script));
  const [after, setAfter] = useState(0);
  const showsFlow = useLatest("showsFlow");
  const pointing = useLatest("pointing");
  const offer = useLatest("offer");
  const own = useOwnNames();
  const [isSimple, setIsSimple] = useSimple();
  const [wantsReference, setWantsReference] = useState<boolean | null>(null);
  const showsReference = wantsReference ?? width >= ROOM_FOR_BOTH;
  const [pointed, setPointed] = useState<Entry | null>(null);
  const flow = useLatest("flow");
  const {host, receive, save} = useFlowHost(
    (asked) => send({type: "askFlow", text: asked}),
    () => send({type: "saveScript"}),
  );
  useEffect(() => {
    if (flow.answer !== null) receive(flow.text, flow.answer);
  }, [flow]);
  const caret = useRef<Caret>({at: 0, moved: false});
  useEffect(() => setText(draftOf(script)), [script]);
  useEffect(() => {
    caret.current = {at: firstBodyEnd(withSpaces(script?.text ?? "")), moved: false};
  }, [script?.stage, script?.name]);
  useEffect(() => {
    if (!unsaved) setAfter(log[log.length - 1]?.id ?? 0);
  }, [unsaved]);
  const problem = useMemo(() => {
    if (script === null) return null;
    return script.shader ? shaderProblem(shaders, script.name) : problemOf(log, script, after);
  }, [log, shaders, script, after]);
  const isFlow = showsFlow && script !== null && !script.shader;
  const run = useFlowRun(isFlow ? script : null, script === null ? "" : asWritten(text, script.text), send);
  if (script === null) {
    return (
      <Empty icon="script" text="Open one of your scripts, or select an actor and give it one" height={height}>
        <button className="action" onClick={() => goTo("scripts")}>Show my scripts</button>
        {stage !== "" && <button className="action" onClick={() => send({type: "stageScript"})}>{`Script of this ${one}`}</button>}
      </Empty>
    );
  }

  const change = (next: string) => {
    setText(next);
    keepDraft(script, next);
    send({type: "editScript", text: asWritten(next, script.text)});
  };
  const ask = (next: string, at: number) => send({type: "askHints", ...endOf(asWritten(next.slice(0, at), script.text))});
  const all: Placed[] = [...(problem === null ? [] : [problem]), ...failures, ...problems];
  const place = `${script.stage}/${script.name}`;
  const world = {
    kinds: POINT_AT,
    pointed: pointing?.script === place ? pointing.pointed : null,
    onPoint: (aim: Aim) => startPointing(aim, place, send),
    onTaken: () => setPointing(null),
  };
  const offered = offer?.script === place ? offer.example : undefined;
  const lines = new Set(all.map(({line}) => line));
  const [shown] = all;
  const saved = unsaved ? "Save" : "Saved";
  const room = height - HEAD - PROBLEM - (results.length > 0 ? TESTS : 0);

  return (
    <div className="column">
      <div className="script-head" style={{height: HEAD}}>
        <Icon name="script" color={COLORS.area} />
        <span className="strong">{script.shader ? shaderTitle(script.name) : scriptTitle(script)}</span>
        <span className="quiet">{`${script.name}.${script.shader ? "hlsl" : "luau"}`}</span>
        {!script.shader && (
          <div className="flow-switch">
            <button className={showsFlow ? "action" : "action on"} onClick={() => setShowsFlow(false)}>
              Code
            </button>
            <button className={showsFlow ? "action on" : "action"} onClick={() => setShowsFlow(true)}>
              Flow
            </button>
          </div>
        )}
        {isFlow && (
          <div className="flow-switch">
            <button className={isSimple ? "action on" : "action"} onClick={() => setIsSimple(true)}>
              Simple
            </button>
            <button className={isSimple ? "action" : "action on"} onClick={() => setIsSimple(false)}>
              Everything
            </button>
          </div>
        )}
        <div className="grow" />
        <button className={unsaved ? "action primary" : "action"} onClick={save}>
          <Icon name="save" size={12} color={unsaved ? COLORS.white : COLORS.text} />
          <span>{connected ? "Apply to the game" : saved}</span>
        </button>
        {tests.length > 0 && (
          <button className="action" disabled={unsaved} onClick={() => send(runOf(script, tests))}>
            <Icon name="play" size={12} />
            <span>Run tests</span>
          </button>
        )}
        {!isFlow && (
          <button className={showsReference ? "action on" : "action"} onClick={() => setWantsReference(!showsReference)}>
            <Icon name="search" size={12} />
            <span>Reference</span>
          </button>
        )}
        <button className="action" onClick={() => send({type: "openScriptOutside"})}>
          <Icon name="open" size={12} />
          <span>Open in my editor</span>
        </button>
        {unsaved ? (
          <SureButton className="action" sure="Discard changes" onSure={() => send({type: "closeScript"})}>
            <Icon name="close" size={11} />
            <span>Discard</span>
          </SureButton>
        ) : (
          <button className="action" onClick={() => send({type: "closeScript"})}>
            <Icon name="close" size={11} />
            <span>Close</span>
          </button>
        )}
      </div>
      <div className="script-body" style={{height: room}}>
        {isFlow && (
          <FlowEditor
            name={place}
            who={roleOf(script)}
            textOf={() => asWritten(text, script.text)}
            pack={packOf(SCRIPTS[roleOf(script)])}
            plugin="courage"
            simple={isSimple}
            host={host}
            width={width}
            height={room}
            onChange={([edited]) => edited !== undefined && change(withSpaces(edited.text))}
            run={run}
            world={world}
            own={own}
            offered={offered}
            onOffered={() => offerFlow(null)}
            onEditSaved={() => setShowsFlow(true)}
          />
        )}
        {!isFlow && (
          <div className="grow">
            <CodeField text={text} problemLine={problem?.line ?? null} problemLines={lines} hints={hints} height={room} caret={caret} onChange={change} onAsk={ask} />
          </div>
        )}
        {showsReference && !isFlow && (
          <div className="script-reference" style={{width: Math.min(REFERENCE, Math.max(0, width - LEAST_CODE))}}>
            <Reference
              key={String(script.shader)}
              shader={script.shader}
              actors={actors}
              height={room}
              onPoint={setPointed}
              onPick={(entry) => {
                const next = insertEntry(text, caret.current.at, entry);
                caret.current = {at: next.caret, moved: true};
                change(next.text);
              }}
            />
          </div>
        )}
      </div>
      {results.length > 0 && <TestResults results={results} height={TESTS} />}
      <div className={shown === undefined ? "script-problem none" : "script-problem"} style={{height: PROBLEM}}>
        {shown === undefined ? "No problems found" : problemText(shown)}
        {all.length > 1 && <span className="quiet">{`and ${all.length - 1} more`}</span>}
        <div className="grow" />
        {pointed !== null && <span className="pointed">{`${pointed.title}   ${pointed.note}`}</span>}
      </div>
    </div>
  );
}
