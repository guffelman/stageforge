import CutscenePreview from "./CutscenePreview";
import LiveBar from "./LiveBar";
import type {PanelProps} from "./panel";
import SelectBox from "./SelectBox";
import PointBar from "./PointBar";
import {usePointing} from "./pointing";
import {useLatest} from "./store";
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
