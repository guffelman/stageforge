import Icon, {COLORS} from "../controls/Icon";
import {endPointing, POINT_AT} from "../script/pointing";
import type {Send} from "../state/protocol";
import type {Pointing} from "../state/store";

export default function PointBar({pointing, send}: {pointing: Pointing; send: Send}) {
  return (
    <div className="view-group point-bar">
      <Icon name="stage" size={13} color={COLORS.area} />
      <span className="strong">{pointing.told === "" ? POINT_AT[pointing.aim.kind] : pointing.told}</span>
      <button className="view-word" onClick={() => endPointing(pointing, null, send)}>
        Cancel
      </button>
    </div>
  );
}
