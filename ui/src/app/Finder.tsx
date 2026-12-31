import type {CrElement} from "@getcreact/creact";
import {useEffect, useMemo, useRef, useState} from "react";

import {matcher} from "../controls/filter";
import Icon, {COLORS, type IconName} from "../controls/Icon";
import List from "../controls/List";
import {useKeys} from "../controls/useKeys";
import {groupOf, GROUPS, objectTitle, scriptTitle, stageTitle} from "../courage";
import {openPanel, setFinding} from "../state/layouts";
import {useOpenPlace} from "../stage/PlacePanel";
import {usePlaceWord} from "../stage/placeWord";
import type {Send} from "../state/protocol";
import {useGoTo, useLatest} from "../state/store";
import {usePanels} from "./panels";

const MOST = 200;
const LIST_HEIGHT = 352;

interface Found {
  key: string;
  title: string;
  note: string;
  code?: string;
  icon: IconName;
  color: string;
  open: () => void;
}

function useEverything(send: Send): Found[] {
  const {names, own, places} = useLatest("stages");
  const {parts} = useLatest("play");
  const place = useOpenPlace();
  const word = usePlaceWord();
  const {stage, objects} = useLatest("scene");
  const {talks} = useLatest("talks");
  const {cutscenes} = useLatest("cutscenes");
  const {missions} = useLatest("missions");
  const {items} = useLatest("items");
  const {effects} = useLatest("effects");
  const {scripts} = useLatest("files");
  const goTo = useGoTo();
  const panels = usePanels();
  return useMemo(() => {
    const numbered = (list: {name: string; number: number}[], place: string, note: string, icon: IconName, color: string): Found[] =>
      list.map(({name, number}) => ({key: `${place}/${number}`, title: name, note, icon, color, open: () => goTo(`${place}/${number}`)}));
    return [
      ...[...panels.values()].map(({key, title, icon}): Found => ({key: `panel ${key}`, title, note: "Panel", icon, color: COLORS.quiet, open: () => openPanel(key)})),
      ...places.map(({stage: name, title, objects: count}): Found => ({key: `stage ${name}`, title, note: `${word.One} with ${count.toLocaleString()} objects`, icon: "stage", color: COLORS.stage, open: () => send({type: "open", stage: name})})),
      ...(parts.includes("worlds") ? [] : [...own, ...names]).map((name): Found => ({key: `stage ${name}`, title: stageTitle(name), note: own.includes(name) ? `Your ${word.one}` : `${word.One} ${name}`, code: name, icon: "stage", color: COLORS.stage, open: () => send({type: "open", stage: name})})),
      ...numbered(talks, "talks", "Dialog", "talk", COLORS.actor),
      ...numbered(cutscenes, "cutscenes", "Cutscene", "scene", COLORS.exit),
      ...numbered(missions, "missions", "Mission", "check", COLORS.arrival),
      ...numbered(items, "items", "Item", "item", COLORS.chest),
      ...numbered(effects, "effects", "Effect", "weather", COLORS.water),
      ...scripts.map((script): Found => ({key: `script ${script.stage}/${script.name}`, title: scriptTitle(script), note: "Script", icon: "script", color: COLORS.door, open: () => {
        send({type: "openScript", ...script});
        goTo("script");
      }})),
      ...objects.filter(({path, row}) => path === null && !row).map((object): Found => ({key: `object ${object.id}`, note: `In ${place?.title ?? stageTitle(stage)}`, code: object.name, ...GROUPS[groupOf(object.name, object.kind)], title: objectTitle(object), open: () => {
        openPanel("view");
        send({type: "select", id: object.id, frame: true});
      }})),
    ];
  }, [panels, names, own, places, parts, place, word, stage, objects, talks, cutscenes, missions, items, effects, scripts, goTo, send]);
}

export default function Finder({send}: {send: Send}) {
  const close = () => setFinding(false);
  const everything = useEverything(send);
  const [words, setWords] = useState("");
  const [at, setAt] = useState(0);
  const field = useRef<CrElement>(null);
  useEffect(() => field.current?.focus(), []);
  const found = useMemo(() => {
    const matches = matcher(words);
    return everything.filter(({title, code = ""}) => matches(`${title} ${code}`)).slice(0, MOST);
  }, [everything, words]);
  const open = (entry?: Found) => {
    if (entry === undefined) return;
    close();
    entry.open();
  };
  useKeys({
    Escape: close,
    Enter: () => open(found[at]),
    ArrowDown: () => setAt(Math.min(at + 1, found.length - 1)),
    ArrowUp: () => setAt(Math.max(at - 1, 0)),
  });
  return (
    <div className="cover finder-cover" onClick={close}>
      <div className="dialog wide finder" onClick={(event) => event.stopPropagation()}>
        <div className="finder-field">
          <Icon name="search" size={15} color={COLORS.quiet} />
          <input
            ref={field}
            className="search-input"
            placeholder="Find anything in your mod and the game"
            value={words}
            onChange={(event) => {
              setWords(event.target.value);
              setAt(0);
            }}
          />
        </div>
        <List items={found} height={LIST_HEIGHT} shown={at} keyOf={({key}) => key}>
          {(entry) => (
            <div className={entry === found[at] ? "line chosen" : "line"} style={{paddingLeft: 14}} onClick={() => open(entry)}>
              <Icon name={entry.icon} size={13} color={entry.color} />
              <span className="line-name">{entry.title}</span>
              <div className="grow" />
              <span className="quiet">{entry.note}</span>
            </div>
          )}
        </List>
      </div>
    </div>
  );
}
