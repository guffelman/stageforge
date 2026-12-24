import {useEffect, useMemo, useRef, useState} from "react";

import CodeField, {type Caret} from "./CodeField";
import Empty from "./Empty";
import Icon, {COLORS} from "./Icon";
import type {ShownLine} from "./log";
import {usesTabs, withSpaces, withTabs} from "./luau";
import {fileTitle, scriptTitle} from "./names";
import type {PanelProps} from "./panel";
import Reference from "./Reference";
import {firstBodyEnd, insertEntry} from "./scriptApi";
import type {ScriptFile, ShaderFile} from "./protocol";
import {useLatest} from "./store";

const HEAD = 36;
const PROBLEM = 26;
const REFERENCE = 360;

function problemOf(lines: ShownLine[], {stage, name}: ScriptFile, after: number) {
  const place = `.${stage === "" ? "actors" : stage}.${name}`;
  const found = lines.find(({id, level, text}) => id > after && level === "error" && text.includes(place));
  if (found === undefined) return null;
  const at = /"?\]:(\d+): (.*)$/.exec(found.text);
  return {line: at === null ? null : Number(at[1]), text: at?.[2] ?? found.text};
}

function shaderProblem(shaders: ShaderFile[], name: string) {
  const problem = shaders.find((shader) => shader.name === name)?.problem ?? "";
  const [, line, text] = /^(\d+): (.*)$/.exec(problem) ?? [];
  return problem === "" ? null : {line: line === undefined ? null : Number(line), text: text ?? problem};
}

function asWritten(shown: string, saved: string) {
  if (shown === withSpaces(saved)) return saved;
  return usesTabs(saved) ? withTabs(shown) : shown;
}

export default function ScriptPanel({height, send}: PanelProps) {
  const {script} = useLatest("script");
  const {shaders} = useLatest("files");
  const {scriptUnsaved: unsaved} = useLatest("state");
  const log = useLatest("log");
  const {connected} = useLatest("live");
  const {actors} = useLatest("actors");
  const [text, setText] = useState("");
  const [after, setAfter] = useState(0);
  const [showsReference, setShowsReference] = useState(true);
  const caret = useRef<Caret>({at: 0, moved: false});
  useEffect(() => setText(withSpaces(script?.text ?? "")), [script]);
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
  if (script === null) {
    return <Empty icon="script" text="Open a script from Assets, or select an actor and give it one" height={height} />;
  }

  const change = (next: string) => {
    setText(next);
    send({type: "editScript", text: asWritten(next, script.text)});
  };
  const saved = unsaved ? "Save" : "Saved";
  const room = height - HEAD - (problem === null ? 0 : PROBLEM);

  return (
    <div className="column">
      <div className="script-head" style={{height: HEAD}}>
        <Icon name="script" color={COLORS.area} />
        <span className="strong">{script.shader ? fileTitle(script.name) : scriptTitle(script)}</span>
        <span className="quiet">{`${script.name}.${script.shader ? "hlsl" : "luau"}`}</span>
        <div className="grow" />
        <button className={unsaved ? "action primary" : "action"} onClick={() => send({type: "saveScript"})}>
          <Icon name="save" size={12} color={unsaved ? COLORS.white : COLORS.text} />
          <span>{connected ? "Apply to the game" : saved}</span>
        </button>
        <button className={showsReference ? "action on" : "action"} onClick={() => setShowsReference(!showsReference)}>
          <Icon name="search" size={12} />
          <span>Reference</span>
        </button>
        <button className="action" onClick={() => send({type: "openScriptOutside"})}>
          <Icon name="open" size={12} />
          <span>Open in my editor</span>
        </button>
        <button className="action" onClick={() => send({type: "closeScript"})}>
          <Icon name="close" size={11} />
          <span>{unsaved ? "Discard" : "Close"}</span>
        </button>
      </div>
      <div className="script-body" style={{height: room}}>
        <div className="grow">
          <CodeField text={text} problemLine={problem?.line ?? null} height={room} caret={caret} onChange={change} />
        </div>
        {showsReference && (
          <div className="script-reference" style={{width: REFERENCE}}>
            <Reference
              key={String(script.shader)}
              shader={script.shader}
              actors={actors}
              height={room}
              onPick={(entry) => {
                const next = insertEntry(text, caret.current.at, entry);
                caret.current = {at: next.caret, moved: true};
                change(next.text);
              }}
            />
          </div>
        )}
      </div>
      {problem !== null && (
        <div className="script-problem" style={{height: PROBLEM}}>
          {problem.line === null ? problem.text : `Line ${problem.line}: ${problem.text}`}
        </div>
      )}
    </div>
  );
}
