import {useState} from "react";

import Icon, {COLORS} from "../controls/Icon";
import Popover from "../controls/Popover";
import Segments from "../controls/Segments";
import Slider from "../controls/Slider";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";

const ROUND = 5;
const titleOf = (step: string) => step.charAt(0).toUpperCase() + step.slice(1);

export default function ViewQuality({send}: {send: Send}) {
  const {step, steps, scale, stepScale, ownScale, leastScale, mostScale, width, height} = useLatest("quality");
  const {full, squeezed} = useLatest("progress");
  const [open, setOpen] = useState(false);
  const span = mostScale - leastScale;
  const pickScale = (share: number) => {
    const percent = Math.round((leastScale + share * span) / ROUND) * ROUND;
    if (percent !== scale) send({type: "viewScale", percent});
  };
  const isHeld = full || squeezed;

  return (
    <div className="view-group quality">
      <button className="view-word" onClick={() => setOpen(!open)}>
        <span>{titleOf(step)}</span>
        {isHeld && <span className="quality-held">Memory full</span>}
        <Icon name="closed" size={9} color={COLORS.quiet} />
      </button>
      {open && (
        <Popover className="menu-items quality-card" onClose={() => setOpen(false)}>
          <Segments options={steps.map((key) => ({key, title: titleOf(key)}))} value={step} onPick={(key) => send({type: "quality", step: key})} />
          <div className="quality-row">
            <span>Resolution</span>
            <span className="quiet">{`${scale} %, ${width} x ${height}`}</span>
          </div>
          <Slider share={(scale - leastScale) / span} onChange={pickScale} />
          {ownScale && (
            <button className="view-word" onClick={() => send({type: "viewScale", percent: null})}>
              {`Back to ${stepScale} % from ${titleOf(step)}`}
            </button>
          )}
          {isHeld && <span className="quality-note">The memory for this place is full, so distant detail is held back</span>}
        </Popover>
      )}
    </div>
  );
}
