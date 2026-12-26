import Empty from "../controls/Empty";
import Icon, {COLORS} from "../controls/Icon";
import List from "../controls/List";
import type {PanelProps} from "../controls/panel";
import {actorTitle, fileTitle} from "../courage";
import {type Bar, barsOf, frameTime, gameTime, partsOf} from "../state/profile";
import type {Profile} from "../state/protocol";
import {useLatest} from "../state/store";

const HEAD = 36;
const TITLE = 28;
const GRAPH = 64;
const FULL_FRAME = 1000 / 30;

const shown = (milliseconds: number) => `${milliseconds.toFixed(milliseconds < 1 ? 3 : 1)} ms`;

function History({history}: {history: Profile[]}) {
  const most = Math.max(FULL_FRAME, ...history.map(({slowest}) => slowest * 1000));
  const tall = (milliseconds: number) => (milliseconds / most) * (GRAPH - 8);
  return (
    <div className="profile-history" style={{height: GRAPH}}>
      {history.map((one, index) => (
        <div key={index} className="profile-second" style={{height: tall(one.slowest * 1000)}}>
          <div className="profile-average" style={{height: tall(frameTime(one))}} />
        </div>
      ))}
    </div>
  );
}

function Bars({title, none, bars, height}: {title: string; none: string; bars: Bar[]; height: number}) {
  const most = Math.max(...bars.map(({milliseconds}) => milliseconds));
  return (
    <div className="profile-column">
      <div className="profile-title" style={{height: TITLE}}>{title}</div>
      {bars.length === 0 && <div className="profile-row quiet">{none}</div>}
      <List items={bars} height={height - TITLE} keyOf={({name}) => name}>
        {({name, milliseconds, slowest}) => (
          <div className="profile-row">
            <div className="profile-bar" style={{width: `${(milliseconds / most) * 100}%`}} />
            <span className="profile-name">{name}</span>
            {slowest !== null && <span className="quiet">{`slowest ${shown(slowest)}`}</span>}
            <span className="profile-time">{shown(milliseconds)}</span>
          </div>
        )}
      </List>
    </div>
  );
}

export default function Profiler({height, send}: PanelProps) {
  const {connected, profiling} = useLatest("live");
  const history = useLatest("profiles");
  const last = history[history.length - 1];
  if (!connected && last === undefined) {
    return <Empty icon="time" text="Press Play, then measure what the game and your scripts spend their time on" height={height} />;
  }
  const room = height - HEAD;
  return (
    <div className="column">
      <div className="panel-bar">
        <button className={profiling ? "action on" : "action"} disabled={!connected} onClick={() => send({type: "profile", on: !profiling})}>
          <Icon name={profiling ? "stop" : "play"} size={12} color={COLORS.white} />
          <span>{profiling ? "Stop measuring" : "Measure"}</span>
        </button>
        {last !== undefined && (
          <>
            <span className="strong">{`${Math.round(last.frames / last.seconds)} frames a second`}</span>
            <span className="quiet">{`${shown(gameTime(last))} of work in a frame of ${shown(frameTime(last))}, slowest frame ${shown(last.slowest * 1000)}`}</span>
          </>
        )}
      </div>
      {last !== undefined && (
        <div className="profile-body" style={{height: room}}>
          <div className="profile-column">
            <History history={history} />
            <Bars title="Where the work goes" none="" bars={partsOf(last)} height={room - GRAPH} />
          </div>
          <Bars title="Actors" none="No actors were busy" bars={barsOf(last.actors, last, actorTitle)} height={room} />
          <Bars title="Scripts of this project" none="No scripts ran" bars={barsOf(last.scripts, last, fileTitle)} height={room} />
        </div>
      )}
    </div>
  );
}
