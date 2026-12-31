import Row from "../controls/Row";
import type {WorldAsset} from "../state/protocol";
import {sizeText} from "./looks";

export default function AssetFacts({asset: {kind, area, tags, size, readable}}: {asset: WorldAsset}) {
  return (
    <>
      {kind !== null && <Row label="Kind"><span>{kind.title}</span></Row>}
      {area !== "" && <Row label="Area"><span className="path">{area}</span></Row>}
      {sizeText(size) !== "" && <Row label="Model size"><span>{sizeText(size)}</span></Row>}
      {tags.length > 0 && <Row label="Tags"><span className="path">{tags.join(", ")}</span></Row>}
      {!readable && <Row label="Model"><span className="problem">Its model cannot be read</span></Row>}
    </>
  );
}
