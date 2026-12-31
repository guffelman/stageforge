import {useEffect} from "react";

import Icon, {COLORS} from "../controls/Icon";
import List from "../controls/List";
import {usePages} from "../state/pages";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";
import {countOf, farAway} from "./looks";

const MOST_SHOWN = 8;

function progressText(ready: boolean, done: number, total: number): string {
  if (ready) return "";
  return total === 0 ? "Getting ready to look through the world" : `Looking through the world, ${Math.floor((done / total) * 100)}%`;
}

export default function UsesList({model, send}: {model: string; send: Send}) {
  const uses = useLatest("uses");
  useEffect(() => {
    send({type: "showUses", model});
    return () => send({type: "stopUses"});
  }, [model, send]);
  const isHere = uses.model === model;
  const rows = usePages("uses", {model}, send);
  const {count, listed, ready, done, total, unread} = uses;
  return (
    <>
      {isHere && <span className="quiet">{ready ? `Placed ${countOf(count, "time")}` : progressText(ready, done, total)}</span>}
      {isHere && rows.total > 0 && (
        <List items={rows} height={Math.min(rows.total, MOST_SHOWN) * 22} keyOf={({use}) => use}>
          {({object, region, position, place, area, distance}) => (
            <div className="line" onClick={() => send({type: "goToObject", region, object, model, position})}>
              <Icon name="arrival" size={12} color={COLORS.arrival} />
              <span className="line-name">{farAway(distance)}</span>
              <div className="grow" />
              <span className="quiet">{area === "" ? place : area}</span>
            </div>
          )}
        </List>
      )}
      {isHere && ready && listed < count && <span className="quiet">{`The nearest ${listed.toLocaleString()} are listed`}</span>}
      {isHere && unread > 0 && <span className="problem">{`${countOf(unread, "part")} of the world could not be read`}</span>}
    </>
  );
}
