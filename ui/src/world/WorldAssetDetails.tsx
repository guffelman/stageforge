import Icon, {COLORS} from "../controls/Icon";
import Subject from "../controls/Subject";
import type {AssetRow, Send} from "../state/protocol";
import {useLatest} from "../state/store";
import AssetFacts from "./AssetFacts";
import {lookOf, pictureOf} from "./looks";
import WhereUsed from "./WhereUsed";

const READY = 2;

interface Props {
  asset: AssetRow;
  width: number;
  height: number;
  onClose: () => void;
  send: Send;
}

export default function WorldAssetDetails({asset, width, height, onClose, send}: Props) {
  const drawn = useLatest("drawn");
  const {model, title, kind, picture, state, readable} = asset;
  return (
    <div className="asset-details" style={{width, height}}>
      {(state === READY || drawn.has(picture)) && <img className="asset-picture world-asset-picture" src={pictureOf(picture)} />}
      <Subject {...lookOf(kind?.icon)} title={title} note={model === title ? "" : model}>
        <button className="tool-button" onClick={onClose}>
          <Icon name="close" size={10} color={COLORS.quiet} />
        </button>
      </Subject>
      <div className="asset-actions">
        {readable && (
          <button className="action primary wide" onClick={() => send({type: "addProp", model})}>
            <Icon name="add" size={12} color={COLORS.white} />
            <span>Add it in front of you</span>
          </button>
        )}
        <WhereUsed model={model} send={send} />
        <AssetFacts asset={asset} />
      </div>
    </div>
  );
}
