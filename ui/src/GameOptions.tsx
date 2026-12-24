import {useMemo, useState} from "react";

import {matcher} from "./filter";
import Icon, {COLORS} from "./Icon";
import List from "./List";
import OnOff from "./OnOff";
import type {PanelProps} from "./panel";
import ProjectPage from "./ProjectPage";
import type {GameOption, OptionValue, Send} from "./protocol";
import Search from "./Search";
import Segments from "./Segments";
import {ALL_SETTINGS, pageOf, PROJECT_PAGE} from "./settingsPages";
import Slider from "./Slider";
import {useGoTo, useLatest} from "./store";
import TextField from "./TextField";

interface ControlProps {
  option: GameOption;
  onChange: (value: OptionValue) => void;
}

const BAR_HEIGHT = 36;
const ROW = 30;

type SettingRow = {key: string; heading: string} | {key: string; option: GameOption};

const wordsOf = ({label, heading, help}: GameOption) => `${label} ${heading} ${help}`;
const rounded = (value: number, step: number) => Number((Math.round(value / step) * step).toFixed(4));

function Range({option: {value, unit}, least, most, step, onChange}: ControlProps & {least: number; most: number; step: number}) {
  const [dragged, setDragged] = useState<number | null>(null);
  const shown = dragged ?? Number(value);
  return (
    <>
      <Slider
        share={(shown - least) / (most - least)}
        onChange={(share, preview) => {
          const next = rounded(least + share * (most - least), step);
          setDragged(preview ? next : null);
          if (!preview) onChange(next);
        }}
      />
      <span className="amount">{`${rounded(shown, step)}${unit}`}</span>
    </>
  );
}

function Control({option, onChange}: ControlProps) {
  const {value, choices, range} = option;
  if (range !== null) return <Range option={option} {...range} onChange={onChange} />;
  if (choices.length > 0) {
    const options = choices.map((choice) => ({key: choice.value, title: choice.label}));
    return <Segments options={options} value={value} onPick={onChange} />;
  }
  if (typeof value === "boolean") return <OnOff on={value} onChange={onChange} />;
  return (
    <div className="option-text">
      <TextField
        value={String(value)}
        onCommit={(text) => {
          if (typeof value === "string") onChange(text.trim());
          else if (text.trim() !== "" && Number.isFinite(Number(text))) onChange(Number(text));
        }}
      />
    </div>
  );
}

function withHeadings(options: GameOption[]): SettingRow[] {
  return [...Map.groupBy(options, ({heading}) => heading)].flatMap(([heading, own]) => [
    {key: `heading ${heading} ${own[0]?.id}`, heading},
    ...own.map((option) => ({key: option.id, option})),
  ]);
}

function OptionRow({option, connected, send}: {option: GameOption; connected: boolean; send: Send}) {
  const {id, label, needsGame, note, help} = option;
  return (
    <div className="fact">
      <span className="fact-name">{label}</span>
      <div className="fact-control">
        {needsGame && !connected ? (
          <span className="quiet">Play the game to change this</span>
        ) : (
          <Control option={option} onChange={(value) => send({type: "setOption", id, value})} />
        )}
      </div>
      <span className="fact-text quiet">{note || help}</span>
    </div>
  );
}

export default function GameOptions({height, send}: PanelProps) {
  const {groups} = useLatest("options");
  const {connected} = useLatest("live");
  const place = useLatest("place");
  const goTo = useGoTo();
  const [search, setSearch] = useState("");
  const pages = useMemo(() => {
    const count = groups.reduce((sum, {options}) => sum + options.length, 0);
    return [{title: ALL_SETTINGS, count}, ...groups.map(({title, options}) => ({title, count: options.length}))];
  }, [groups]);
  const page = pages.find(({title}) => pageOf(title) === place)?.title ?? ALL_SETTINGS;
  const showsProject = place === PROJECT_PAGE;
  const rows = useMemo(() => {
    const matches = matcher(search);
    const shown = groups
      .filter(({title}) => page === ALL_SETTINGS || title === page)
      .flatMap(({title, options}) => options.map((option) => ({...option, heading: option.heading || title})));
    return withHeadings(shown.filter((option) => matches(wordsOf(option))));
  }, [groups, page, search]);

  return (
    <div className="settings" style={{height}}>
      <div className="settings-pages">
        <div className={showsProject ? "page on" : "page"} onClick={() => goTo(PROJECT_PAGE)}>
          <Icon name="project" size={13} color={COLORS.chest} />
          <span>Project</span>
        </div>
        <div className="page-line" />
        {pages.map(({title, count}) => (
          <div
            key={title}
            className={!showsProject && title === page ? "page on" : "page"}
            onClick={() => goTo(pageOf(title))}
          >
            <span className="line-name">{title}</span>
            <div className="grow" />
            <span className="quiet">{count}</span>
          </div>
        ))}
      </div>
      {showsProject ? (
        <ProjectPage height={height} send={send} />
      ) : (
        <div className="column grow">
          <div className="panel-bar">
            <span className="strong">{page}</span>
            <div className="grow" />
            <Search hint="Search the settings" value={search} onChange={setSearch} />
          </div>
          <List items={rows} height={height - BAR_HEIGHT} row={ROW} keyOf={({key}) => key}>
            {(row) =>
              "option" in row ? (
                <OptionRow option={row.option} connected={connected} send={send} />
              ) : (
                <div className="fact-heading">{row.heading}</div>
              )
            }
          </List>
        </div>
      )}
    </div>
  );
}
