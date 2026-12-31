import {useEffect, useRef, useState} from "react";

import Icon, {COLORS} from "../controls/Icon";
import type {PanelProps} from "../controls/panel";
import {fileTitle} from "../courage";
import type {FileChanges, KeptVersion, Send} from "../state/protocol";
import {useLatest} from "../state/store";

export const VERSIONS_TAB = "versions";
const SHOWN = 3;
const SCRIPT = ".luau";

type Change = {file: string; told: string; canBringBack: boolean};

const changesIn = ({added, changed, removed}: FileChanges): Change[] => [
  ...changed.map((file) => ({file, told: "Changed", canBringBack: true})),
  ...added.map((file) => ({file, told: "Added", canBringBack: true})),
  ...removed.map((file) => ({file, told: "Removed", canBringBack: false})),
];

const fileWords = (file: string) => (file.endsWith(SCRIPT) ? fileTitle(file.split("/").pop()!.slice(0, -SCRIPT.length)) : file);
const count = (files: number) => (files === 1 ? "1 file" : `${files} files`);

function changeWords(changes: Change[]) {
  const names = changes.slice(0, SHOWN).map(({file}) => fileWords(file)).join(", ");
  return changes.length > SHOWN ? `${names} and ${changes.length - SHOWN} more` : names;
}

function timeWords(when: number) {
  const date = new Date(when * 1000);
  const time = date.toLocaleTimeString([], {hour: "numeric", minute: "2-digit"});
  const isToday = date.toDateString() === new Date().toDateString();
  return isToday ? `Today, ${time}` : `${date.toLocaleDateString([], {month: "short", day: "numeric", year: "numeric"})}, ${time}`;
}

function Version({version, isFirst, send}: {version: KeptVersion; isFirst: boolean; send: Send}) {
  const [isOpen, setIsOpen] = useState(false);
  const [isLeaving, setIsLeaving] = useState(false);
  const {id, title, when, automatic, files} = version;
  const changes = changesIn(version.changes);
  const about = isFirst ? count(files) : changeWords(changes) || "Nothing changed";
  return (
    <div className={automatic ? "version automatic" : "version"}>
      <div className="version-head">
        <Icon name={automatic ? "undo" : "save"} size={13} color={automatic ? COLORS.quiet : COLORS.arrival} />
        <div className="version-about" onClick={() => setIsOpen(!isOpen)}>
          <span className="strong line-name">{title}</span>
          <span className="quiet line-name">{`${timeWords(when)}   ${about}`}</span>
        </div>
        {!isFirst && changes.length > 0 && <button className="link" onClick={() => setIsOpen(!isOpen)}>{isOpen ? "Hide files" : "Show files"}</button>}
        <button className="action small" onClick={() => send({type: "goBackTo", id})}>Go back to this</button>
        {isLeaving && <button className="action small" onClick={() => setIsLeaving(false)}>Keep it</button>}
        <button className="action small" onClick={() => (isLeaving ? send({type: "forgetVersion", id}) : setIsLeaving(true))}>{isLeaving ? "Forget for good" : "Forget"}</button>
      </div>
      {isOpen && !isFirst && changes.map(({file, told, canBringBack}) => (
        <div key={file} className="version-file">
          <span className="quiet version-told">{told}</span>
          <span className="line-name">{file}</span>
          <div className="grow" />
          {canBringBack && <button className="link" onClick={() => send({type: "bringBack", id, file})}>Bring only this back</button>}
        </div>
      ))}
    </div>
  );
}

export default function VersionsPanel({height, send}: PanelProps) {
  const {folder, saved} = useLatest("project");
  const {unsaved, scriptUnsaved} = useLatest("state");
  const {versions, now} = useLatest("versions");
  const [title, setTitle] = useState("");
  const answer = useLatest("versionKept");
  const sent = useRef<string | null>(null);
  useEffect(() => {
    if (answer.kept && title.trim() === sent.current) setTitle("");
    sent.current = null;
  }, [answer]);
  useEffect(() => send({type: "showVersions"}), [folder, saved, unsaved, scriptUnsaved]);
  const changes = changesIn(now);
  const keep = () => {
    if (!saved || title.trim() === "" || sent.current !== null) return;
    sent.current = title.trim();
    send({type: "keepVersion", title: sent.current});
  };
  const first = saved
    ? "A version keeps the whole mod as it is now: everything you made and every setting. You can always go back to it"
    : "Save your mod first, then you can keep versions of it";
  const waiting = changes.length === 0 ? "Nothing changed since the last version" : `${count(changes.length)} changed since the last version: ${changeWords(changes)}`;
  return (
    <div className="versions-panel" style={{height}}>
      <div className="version-keep">
        <input
          className="input"
          value={title}
          disabled={!saved}
          placeholder="What did you just get working?"
          onChange={(event) => setTitle(event.target.value)}
          onKeyDown={(event) => {
            if (event.key === "Enter") keep();
          }}
        />
        <button className="action primary" disabled={!saved || title.trim() === ""} onClick={keep}>Keep this version</button>
      </div>
      <span className="note">{versions.length === 0 ? first : waiting}</span>
      {versions.map((version, at) => <Version key={version.id} version={version} isFirst={at === versions.length - 1} send={send} />)}
    </div>
  );
}
