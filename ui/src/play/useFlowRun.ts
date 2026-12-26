import {useEffect, useMemo, useState} from "react";
import {NOTHING_SEEN, type Run, seenIn} from "luauflow/editor";

import type {OpenScript, Send} from "../state/protocol";
import {useLatest} from "../state/store";

const KEY = "stageforge.watchFlow";
const OFF = "off";

export function useFlowRun(script: OpenScript | null, text: string, send: Send): Run {
  const {connected} = useLatest("live");
  const {scriptUnsaved: unsaved} = useLatest("state");
  const {text: watched, run} = useLatest("flowRun");
  const [isOn, setIsOn] = useState(() => localStorage.getItem(KEY) !== OFF);
  const [marked, setMarked] = useState<number | null>(null);
  const place = script === null ? null : `${script.stage}/${script.name}`;
  useEffect(() => {
    if (place !== null) send({type: "watchFlow", on: isOn});
  }, [place, isOn]);
  const mark = (at: number | null) => {
    setMarked(at);
    send({type: "pauseFlow", at});
  };
  useEffect(() => {
    if (marked !== null) mark(null);
  }, [text]);
  const seen = useMemo(() => (run === null ? NOTHING_SEEN : seenIn(run)), [run]);
  const stateNow = (): Run["state"] => {
    if (!connected) return "stopped";
    if (!isOn) return "off";
    if (watched === text && run !== null) return "on";
    return unsaved ? "unsaved" : "waiting";
  };
  const state = stateNow();
  return {
    state,
    seen: state === "on" ? seen : NOTHING_SEEN,
    marked,
    onPlay: () => send({type: "playGame"}),
    onWatch: () => {
      localStorage.removeItem(KEY);
      setIsOn(true);
    },
    onUnwatch: () => {
      localStorage.setItem(KEY, OFF);
      setIsOn(false);
    },
    onTry: (method, given) => send({type: "tryFlow", script: script!.name, method, given}),
    onForce: ([first, last]) => send({type: "forceFlow", first, last}),
    onMark: mark,
    onContinue: () => send({type: "freeze", on: false}),
  };
}
