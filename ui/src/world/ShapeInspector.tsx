import Icon, {COLORS, iconNamed} from "../controls/Icon";
import List from "../controls/List";
import Row from "../controls/Row";
import Section from "../controls/Section";
import Subject from "../controls/Subject";
import type {LayerShape, Send, ShapeLink} from "../state/protocol";
import {colorOf, farAway} from "./looks";

function shapeText({points, closed, length}: LayerShape): string {
  if (points === 1) return "A point";
  return `${closed ? "An area" : "A line"} with ${points.toLocaleString()} points, ${farAway(length)} ${closed ? "around" : "long"}`;
}

function linkText({id, title}: ShapeLink, {searching, reach, linkProblem}: LayerShape): string {
  if (title !== null) return title === "" ? id : title;
  if (searching) return `${id}, looking for it`;
  return linkProblem === "" ? `${id}, not within ${farAway(reach)}` : `${id}, not found: ${linkProblem}`;
}

export default function ShapeInspector({shape, send}: {shape: LayerShape; send: Send}) {
  const {layer, layerTitle, icon, color, id, title, place, width, facts, links, linkCount} = shape;
  return (
    <div className="inspector">
      <Subject icon={iconNamed(icon, "layers")} color={colorOf(color)} title={title === "" ? id : title} note={layerTitle}>
        <button className="tool-button" onClick={() => send({type: "dropShape"})}>
          <Icon name="close" size={10} color={COLORS.quiet} />
        </button>
      </Subject>
      <Section title="Details">
        <Row label="Shape"><span>{shapeText(shape)}</span></Row>
        {width > 0 && <Row label="Width"><span>{`${width.toFixed(1)} m`}</span></Row>}
        <Row label="Place"><span>{place}</span></Row>
        {facts.map(([name, value], at) => (
          <Row key={at} label={name}><span className="path">{value}</span></Row>
        ))}
        <Row label="Name in the game"><span className="path">{id}</span></Row>
      </Section>
      {linkCount > 0 && (
        <Section title="Leads to" count={linkCount}>
          <List items={links} keyOf={({id: other}) => other}>
            {(link) => (
              <div className={link.title === null ? "line quiet" : "line"} onClick={() => link.title !== null && send({type: "selectShape", layer: link.layer, id: link.id, go: true})}>
                <Icon name="open" size={10} color={COLORS.quiet} />
                <span className="line-name">{linkText(link, shape)}</span>
                {link.title !== null && link.layer !== layer && <span className="quiet">{link.layerTitle}</span>}
              </div>
            )}
          </List>
          {links.length < linkCount && <span className="quiet">{`The first ${links.length} are listed`}</span>}
        </Section>
      )}
    </div>
  );
}
