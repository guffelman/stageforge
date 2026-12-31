import {COLORS} from "../controls/Icon";
import IconTile from "../controls/IconTile";
import type {Disc, Send} from "../state/protocol";

export const CHOOSE_DISC = "Choose your game disc";
export const WHY_DISC = "Stageforge reads the stages, models and sounds from it";
export const PICK_DISC = "Choose disc";

export function discText({problem, reading}: Disc) {
  if (reading) return "Reading your game disc";
  return problem === "" ? WHY_DISC : problem;
}

export default function DiscNotice({disc, send}: {disc: Disc; send: Send}) {
  const failed = disc.problem !== "" && !disc.reading;
  return (
    <div className="disc-notice">
      <IconTile icon={failed ? "warning" : "disc"} color={COLORS.chest} />
      <div className="module-about">
        <span className="strong">{CHOOSE_DISC}</span>
        <span className={failed ? "module-reason" : "quiet"}>{discText(disc)}</span>
      </div>
      <button className="action primary" disabled={disc.reading} onClick={() => send({type: "chooseDisc"})}>{PICK_DISC}</button>
    </div>
  );
}
