import {useBridge, useBridgeEvent} from "@getcreact/creact";
import {useCallback, useEffect, useMemo, useState} from "react";

import type {
  Actor,
  Arrival,
  Clips,
  Command,
  EditorState,
  Event,
  LeaveCommand,
  ListedObject,
  Message,
  Play,
  Send,
} from "./protocol";

const MESSAGE_TIME = 5000;
const INITIAL_STATE: EditorState = {
  selected: null,
  tool: "move",
  snapping: false,
  speed: 0,
  hour: 12,
  layer: 0,
  room: null,
  solids: false,
  canUndo: false,
  canRedo: false,
  unsaved: false,
};
const NO_CLIPS: Clips = {clips: [], playing: null, default: null, motions: [], motion: ""};
const NO_PLAY: Play = {state: "stopped", framework: "", frameworks: [], program: "", problems: []};

function arrivalsIn(objects: ListedObject[]): Arrival[] {
  return objects.flatMap(({room, arrival}) => (room !== null && arrival !== null ? [{room, spawn: arrival}] : []));
}

export function useEditor() {
  const bridge = useBridge<Command, Event>();
  const [stages, setStages] = useState<string[]>([]);
  const [own, setOwn] = useState<string[]>([]);
  const [actors, setActors] = useState<Actor[]>([]);
  const [stage, setStage] = useState("");
  const [objects, setObjects] = useState<ListedObject[]>([]);
  const [elsewhere, setElsewhere] = useState<Record<string, Arrival[]>>({});
  const [state, setState] = useState(INITIAL_STATE);
  const [clips, setClips] = useState(NO_CLIPS);
  const [scripts, setScripts] = useState<string[]>([]);
  const [play, setPlay] = useState(NO_PLAY);
  const [loading, setLoading] = useState(false);
  const [message, setMessage] = useState<Message | null>(null);
  const [leaving, setLeaving] = useState<LeaveCommand | null>(null);

  useBridgeEvent<Event>((event) => {
    switch (event.type) {
      case "stages":
        setStages(event.names);
        return setOwn(event.own);
      case "scene":
        if (event.stage !== stage) setElsewhere({});
        setStage(event.stage);
        return setObjects(event.objects);
      case "arrivals": return setElsewhere((before) => ({...before, [event.stage]: event.arrivals}));
      case "actors": return setActors(event.actors);
      case "state": return setState(event);
      case "clips": return setClips(event);
      case "scripts": return setScripts(event.names);
      case "play": return setPlay(event);
      case "loading": return setLoading(event.active);
      case "message": return setMessage(event);
      case "quitting": return setLeaving({type: "quit"});
    }
  });
  useEffect(() => bridge.dispatch({type: "ready"}), [bridge]);
  useEffect(() => {
    if (message === null) return;
    const timer = setTimeout(() => setMessage(null), MESSAGE_TIME);
    return () => clearTimeout(timer);
  }, [message]);

  const {unsaved} = state;
  const send: Send = useCallback(
    (command) => {
      const leaves = command.type === "open" || command.type === "create" || command.type === "follow";
      if (leaves && unsaved && command.save === undefined) setLeaving(command);
      else bridge.dispatch(command);
    },
    [bridge, unsaved],
  );
  const arrivals = useMemo(() => ({...elsewhere, [stage]: arrivalsIn(objects)}), [elsewhere, stage, objects]);
  const places = useMemo(() => ({stages, own, arrivals}), [stages, own, arrivals]);

  return {stage, objects, places, actors, state, clips, scripts, play, loading, message, leaving, setLeaving, send};
}
