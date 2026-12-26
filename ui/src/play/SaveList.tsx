import {useMemo, useState} from "react";

import Empty from "../controls/Empty";
import {matcher} from "../controls/filter";
import Icon, {COLORS} from "../controls/Icon";
import List from "../controls/List";
import Search from "../controls/Search";
import {saveName, stageTitle} from "../courage";
import type {SavedGame, Send} from "../state/protocol";
import {useLatest} from "../state/store";

const ROW = 34;
const LIST_HEIGHT = 210;
const NO_GAMES: SavedGame[] = [];

interface EntryProps {
  title: string;
  note: string;
  stage?: string;
  on: boolean;
  onPick: () => void;
}

function Entry({title, note, stage = "", on, onPick}: EntryProps) {
  return (
    <div className={on ? "save on" : "save"} onClick={onPick}>
      <div className="save-mark">{on && <Icon name="check" size={12} color={COLORS.white} />}</div>
      <div className="save-about">
        <span className="line-name">{title}</span>
        <span className="quiet line-name">{note}</span>
      </div>
      <span className="quiet">{stage}</span>
    </div>
  );
}

export default function SaveList({send}: {send: Send}) {
  const {folders, chosen} = useLatest("saves");
  const [picked, setPicked] = useState<string | null>(null);
  const [search, setSearch] = useState("");
  const holdsChosen = folders.find(({games}) => games.some(({file}) => file === chosen?.file));
  const folder = folders.find(({path}) => path === picked) ?? holdsChosen ?? folders[0];
  const games = folder?.games ?? NO_GAMES;
  const shown = useMemo(() => {
    const matches = matcher(search);
    return games.filter(({name, player, stage}) => matches(`${saveName(name)} ${player} ${stageTitle(stage)}`));
  }, [games, search]);

  return (
    <div className="play-saves">
      <div className="play-folders">
        {folders.map(({path, title, games: {length}, added}) => (
          <div key={path} className={path === folder?.path ? "page on" : "page"} onClick={() => setPicked(path)}>
            <Icon name="folder" size={13} color={COLORS.quiet} />
            <span className="line-name">{title}</span>
            <div className="grow" />
            {added && path === folder?.path ? (
              <button className="tool-button" onClick={() => send({type: "removeSaves", folder: path})}>
                <Icon name="remove" size={12} />
              </button>
            ) : (
              <span className="quiet">{length}</span>
            )}
          </div>
        ))}
        <div className="grow" />
        <button className="tool-text wide" onClick={() => send({type: "addSaves"})}>
          <Icon name="add" size={12} color={COLORS.quiet} />
          <span>Add a folder</span>
        </button>
        <button className="tool-text wide" onClick={() => send({type: "chooseSave"})}>
          <Icon name="open" size={12} color={COLORS.quiet} />
          <span>Open a save file</span>
        </button>
      </div>
      <div className="play-list">
        <Search hint={`Search ${games.length} saves`} value={search} onChange={setSearch} />
        <Entry title="New game" note="From the very beginning" on={chosen === null} onPick={() => send({type: "useSave"})} />
        {shown.length === 0 ? (
          <Empty
            icon="save"
            text={search === "" ? "No saves in this folder" : "Nothing here matches"}
            height={LIST_HEIGHT}
          />
        ) : (
          <List items={shown} height={LIST_HEIGHT} row={ROW} keyOf={({file, slot}) => `${file}#${slot}`}>
            {({file, slot, name, player, stage}) => (
              <Entry
                title={saveName(name)}
                note={`${player}, slot ${slot + 1}`}
                stage={stageTitle(stage)}
                on={file === chosen?.file && slot === chosen.slot}
                onPick={() => send({type: "useSave", file, slot})}
              />
            )}
          </List>
        )}
      </div>
    </div>
  );
}
