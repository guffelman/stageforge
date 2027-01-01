import Dialog from "../controls/Dialog";
import {COLORS} from "../controls/Icon";
import {fileTitle, stageTitle} from "../courage";
import type {KeptWork, Send} from "../state/protocol";
import {useLatest} from "../state/store";

const HOUR = 60;
const DAY = 24 * HOUR;

const count = (number: number, unit: string) => `${number} ${unit}${number === 1 ? "" : "s"} ago`;

function ageOf(minutes: number): string {
  if (minutes < 1) return "less than a minute ago";
  if (minutes < HOUR) return count(minutes, "minute");
  if (minutes < DAY) return count(Math.floor(minutes / HOUR), "hour");
  return count(Math.floor(minutes / DAY), "day");
}

function placeOf({stage, script}: KeptWork): string {
  const places = [stage && stageTitle(stage), script && fileTitle(script)].filter((place) => place !== "");
  return places.length === 0 ? "the project" : places.join(" and ");
}

function noteOf(kept: KeptWork): string {
  const closed = `Stageforge closed before you saved ${placeOf(kept)}, ${ageOf(kept.minutes)}.`;
  if (kept.changed.length === 0) return `${closed} Your saved project is as you left it`;
  return `${closed} These saved files changed after that: ${kept.changed.join(", ")}. The version you do not pick is kept in ${kept.aside}`;
}

export default function Recovery({send}: {send: Send}) {
  const {kept} = useLatest("recovery");
  const start = useLatest("start");
  if (kept === null || start !== null) return null;
  return (
    <Dialog
      icon="save"
      color={COLORS.path}
      title="Bring back your unsaved changes?"
      note={noteOf(kept)}
      actions={[
        {title: "Bring them back", onPick: () => send({type: "takeBack"})},
        {title: "Drop them", onPick: () => send({type: "dropUnsaved"})},
      ]}
    />
  );
}
