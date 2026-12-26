import {useMemo, useState} from "react";

import {matcher} from "../controls/filter";
import Icon, {COLORS} from "../controls/Icon";
import List from "../controls/List";
import OptionControl from "../controls/OptionControl";
import type {PanelProps} from "../controls/panel";
import Search from "../controls/Search";
import Segments from "../controls/Segments";
import type {OptionValue, Send} from "../state/protocol";
import {useGoTo, useLatest, usePlace} from "../state/store";
import ModHeader from "./ModHeader";
import ProjectPage from "./ProjectPage";
import {gamePages, modPages, PROJECT_PAGE, SETTINGS} from "./settingsPages";
import type {OwnedOption, SettingsPage} from "./settingsPages";

const BAR_HEIGHT = 36;
const MOD_HEADER_HEIGHT = 48;
const ROW = 30;

type Source = "all" | "game" | "mods";
type SettingRow = {key: string; heading: string} | OwnedOption;

const wordsOf = ({heading, option: {label, help}, mod}: OwnedOption) => `${label} ${heading} ${help} ${mod?.name ?? ""}`;

function withHeadings(options: OwnedOption[]): SettingRow[] {
  const groups = Map.groupBy(options, ({heading, mod}) => `${mod?.folder ?? ""} ${heading}`);
  return [...groups].flatMap(([key, rows]) => [{key: `heading ${key}`, heading: rows[0]?.heading ?? ""}, ...rows]);
}

interface OptionRowProps {
  owned: OwnedOption;
  source: string | null;
  connected: boolean;
  send: Send;
}

function OptionRow({owned: {option, mod}, source, connected, send}: OptionRowProps) {
  const {id, label, needsGame, note, help} = option;
  const change = (value: OptionValue) =>
    send(mod === null ? {type: "setOption", id, value} : {type: "setModOption", folder: mod.folder, id, value});
  return (
    <div className="fact">
      <span className="fact-name">{label}</span>
      <div className="fact-control">
        {needsGame && !connected ? (
          <span className="quiet">Play the game to change this</span>
        ) : (
          <OptionControl option={option} onChange={change} />
        )}
      </div>
      <span className="fact-text quiet">{note || help}</span>
      {source !== null && <span className={mod === null ? "source" : "source from-mod"}>{source}</span>}
    </div>
  );
}

interface PageLinkProps {
  page: SettingsPage;
  chosen: boolean;
  onPick: () => void;
}

function PageLink({page: {title, mod, options}, chosen, onPick}: PageLinkProps) {
  const isOff = mod?.on === false;
  return (
    <div className={chosen ? "page on" : "page"} onClick={onPick}>
      {mod !== null && <Icon name="script" size={13} color={isOff ? COLORS.quiet : COLORS.actor} />}
      <span className={isOff ? "line-name quiet" : "line-name"}>{title}</span>
      <div className="grow" />
      <span className="quiet">{isOff ? "off" : options.length}</span>
    </div>
  );
}

function emptyNote({mod}: SettingsPage) {
  if (mod === null) return "No settings here. Add mods on the Project page";
  return mod.problem ?? "This mod does not list its settings. It can, in assets/settings.json";
}

export default function GameOptions({height, send}: PanelProps) {
  const {groups} = useLatest("options");
  const {mods} = useLatest("otherMods");
  const {framework, frameworks} = useLatest("play");
  const {connected} = useLatest("live");
  const place = usePlace("settings");
  const goTo = useGoTo();
  const [search, setSearch] = useState("");
  const [source, setSource] = useState<Source>("all");
  const game = frameworks.find(({id}) => id === framework)?.title ?? "Game";
  const ofGame = useMemo(() => gamePages(groups), [groups]);
  const ofMods = useMemo(() => modPages(mods), [mods]);
  const owners = useMemo(
    () =>
      [
        {key: "game", title: game, pages: ofGame},
        {key: "mods", title: "Mods", pages: ofMods},
      ].filter(({key, pages}) => source === key || (source === "all" && pages.length > 0)),
    [game, ofGame, ofMods, source],
  );
  const all = useMemo<SettingsPage>(() => {
    const options = owners.flatMap(({pages}) => pages.flatMap((one) => (one.mod?.on === false ? [] : one.options)));
    return {place: SETTINGS, title: "All", mod: null, options};
  }, [owners]);
  const page = [...ofGame, ...ofMods].find((one) => one.place === place) ?? all;
  const showsProject = place === PROJECT_PAGE;
  const rows = useMemo(() => {
    const matches = matcher(search);
    return withHeadings(page.options.filter((option) => matches(wordsOf(option))));
  }, [page, search]);
  const links = (pages: SettingsPage[]) =>
    pages.map((one) => (
      <PageLink key={one.place} page={one} chosen={!showsProject && one === page} onPick={() => goTo(one.place)} />
    ));
  const listHeight = height - BAR_HEIGHT - (page.mod === null ? 0 : MOD_HEADER_HEIGHT);

  return (
    <div className="settings" style={{height}}>
      <div className="settings-pages">
        <div className={showsProject ? "page on" : "page"} onClick={() => goTo(PROJECT_PAGE)}>
          <Icon name="project" size={13} color={COLORS.chest} />
          <span>Project</span>
        </div>
        {links([all])}
        {owners.map(({key, title, pages}) => (
          <div key={key}>
            <div className="page-owner">{title}</div>
            {links(pages)}
          </div>
        ))}
      </div>
      {showsProject ? (
        <ProjectPage height={height} send={send} />
      ) : (
        <div className="column grow">
          {page.mod !== null && <ModHeader mod={page.mod} send={send} />}
          <div className="panel-bar">
            <Segments<Source>
              options={[
                {key: "all", title: "All"},
                {key: "game", title: game},
                {key: "mods", title: "Mods"},
              ]}
              value={source}
              onPick={(next) => {
                setSource(next);
                goTo(SETTINGS);
              }}
            />
            {page !== all && <span className="strong">{page.mod === null ? page.title : "Settings from this mod"}</span>}
            <div className="grow" />
            <Search hint="Search the settings" value={search} onChange={setSearch} />
          </div>
          {page.options.length === 0 ? (
            <span className="page-note quiet">{emptyNote(page)}</span>
          ) : (
            <List items={rows} height={listHeight} row={ROW} keyOf={({key}) => key}>
              {(row) =>
                "option" in row ? (
                  <OptionRow
                    owned={row}
                    source={page === all ? (row.mod?.name ?? game) : null}
                    connected={connected}
                    send={send}
                  />
                ) : (
                  <div className="fact-heading">{row.heading}</div>
                )
              }
            </List>
          )}
        </div>
      )}
    </div>
  );
}
