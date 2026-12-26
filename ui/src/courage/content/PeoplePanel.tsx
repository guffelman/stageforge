import {useMemo, useState} from "react";

import groups from "../../../game/actor_groups.json";
import places from "../../../game/actor_places.json";
import Icon, {COLORS} from "../../controls/Icon";
import type {PanelProps} from "../../controls/panel";
import Search from "../../controls/Search";
import {openWorkspace} from "../../state/layouts";
import {setShowsFlow, useLatest} from "../../state/store";
import {GROUPS} from "../groups";
import {actorTitle, stageTitle} from "../names";

export const PEOPLE_TAB = "people";
const KINDS = ["people", "animals", "enemies", "bosses"] as const;
type Kind = (typeof KINDS)[number];
const ELSEWHERE = "Only in scenes, or made by others";

const placesOf: Record<string, string[]> = places;
const homesOf = (name: string) => [...new Set((placesOf[name] ?? []).map(stageTitle))];

interface Someone {
  name: string;
  title: string;
  homes: string[];
}

const ALL: Record<Kind, Someone[]> = {people: [], animals: [], enemies: [], bosses: []};
for (const kind of KINDS) {
  ALL[kind] = groups[kind].map((name) => ({name, title: actorTitle(name), homes: homesOf(name)})).sort((one, other) => one.title.localeCompare(other.title));
}

function byPlace(all: Someone[], words: string): [string, Someone[]][] {
  const wanted = words.trim().toLowerCase();
  const shown = all.filter(({name, title, homes}) => [name, title, ...homes].some((one) => one.toLowerCase().includes(wanted)));
  const grouped = Map.groupBy(shown, ({homes}) => homes[0] ?? ELSEWHERE);
  return [...grouped].sort(([one], [other]) => Number(one === ELSEWHERE) - Number(other === ELSEWHERE) || one.localeCompare(other));
}

export default function PeoplePanel({height, send}: PanelProps) {
  const {scripts} = useLatest("files");
  const [kind, setKind] = useState<Kind>("people");
  const [words, setWords] = useState("");
  const inPlaces = useMemo(() => byPlace(ALL[kind], words), [kind, words]);
  const changed = new Set(scripts.filter(({stage}) => stage === "").map(({name}) => name));
  const {icon, color} = GROUPS[kind];
  const open = (name: string) => {
    setShowsFlow(true);
    openWorkspace("code");
    send({type: "actorScript", name, empty: true});
  };
  return (
    <div className="people-panel" style={{height}}>
      <span className="quiet">Pick someone, then pick what should happen: sell things, give gifts, ask for help, play a game and more. It works wherever they are in the game.</span>
      <div className="people-head">
        {KINDS.map((one) => (
          <button key={one} className={one === kind ? "action on" : "action"} onClick={() => setKind(one)}>
            {GROUPS[one].title}
          </button>
        ))}
        <Search hint="Name or place" value={words} onChange={setWords} />
      </div>
      {inPlaces.length === 0 && <span className="quiet">Nobody has that name</span>}
      {inPlaces.map(([place, inside]) => (
        <div key={place} className="people-place">
          <span className="strong">{place}</span>
          <div className="people-tiles">
            {inside.map(({name, title, homes}) => (
              <div key={name} className={changed.has(name) ? "person-tile changed" : "person-tile"} onClick={() => open(name)}>
                <Icon name={changed.has(name) ? "script" : icon} size={14} color={changed.has(name) ? COLORS.area : color} />
                <div className="person-words">
                  <span className="line-name">{title}</span>
                  <span className="quiet line-name">{changed.has(name) ? "Has a script" : homes.length > 1 ? `Also in ${homes.slice(1).join(", ")}` : name}</span>
                </div>
              </div>
            ))}
          </div>
        </div>
      ))}
    </div>
  );
}
