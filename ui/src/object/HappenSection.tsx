
import Icon, {COLORS} from "../controls/Icon";
import {HERO, nearSpot, objectTitle, PLAYER} from "../courage";
import {spotCode} from "../luau/luau";
import {isBuiltIn, placeOfScript} from "../project/plugins";
import {openWorkspace} from "../state/layouts";
import type {SceneObject, Send} from "../state/protocol";
import {offerFlow, setShowsFlow, useLatest} from "../state/store";

const takesScript = ({kind, row, lamp, name}: SceneObject) => kind === "creature" || (kind !== "model" && kind !== "pathPoint" && !row && lamp === null && name !== PLAYER);

export default function HappenSection({object, send}: {object: SceneObject; send: Send}) {
  const {stage} = useLatest("scene");
  const {about} = useLatest("plugins");
  const place = placeOfScript(object.script, stage);
  if (object.script !== "" && isBuiltIn(about, place.stage)) return null;
  const isOwn = takesScript(object);
  const start = () => {
    setShowsFlow(true);
    openWorkspace("code");
    if (!isOwn) {
      if (!object.row) offerFlow({script: `${stage}/stage`, example: nearSpot(objectTitle(object), spotCode(object.spot))});
      send({type: "stageScript", empty: true});
    } else if (object.script === "") send({type: "newScript", empty: true});
    else send({type: "openScript", ...place});
  };
  return (
    <div className="section-body happen">
      <button className="action primary" onClick={start}>
        <Icon name="play" size={12} color={COLORS.white} />
        <span>{object.script === "" ? "Make something happen" : "See what happens here"}</span>
      </button>
      <span className="note">{isOwn ? `When ${HERO} comes near, talks to it, uses it and more` : `When ${HERO} walks up to it`}</span>
    </div>
  );
}
