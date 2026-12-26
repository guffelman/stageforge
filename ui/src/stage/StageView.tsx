import type {PanelProps} from "../controls/panel";
import {CutscenePreview} from "../courage";
import LiveBar from "../play/LiveBar";
import {usePointing} from "../script/pointing";
import {useLatest} from "../state/store";
import PointBar from "./PointBar";
import SelectBox from "./SelectBox";
import ViewTools from "./ViewTools";

export default function StageView({width, height, send}: PanelProps) {
  const {model} = useLatest("model");
  const {active: loading} = useLatest("loading");
  const {stage} = useLatest("scene");
  const pointing = useLatest("pointing");
  usePointing(send);
  const isPointing = pointing !== null && pointing.pointed === null;
  return (
    <div className="view">
      {isPointing && <PointBar pointing={pointing} send={send} />}
      {!isPointing && model === null && stage !== "" && <ViewTools send={send} />}
      <LiveBar send={send} />
      <CutscenePreview send={send} />
      <SelectBox width={width} height={height} />
      {loading && <span className="view-note">Loading rooms...</span>}
    </div>
  );
}
