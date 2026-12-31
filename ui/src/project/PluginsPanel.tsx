import {useState} from "react";
import Empty from "../controls/Empty";
import Icon, {COLORS} from "../controls/Icon";
import NameButton from "../controls/NameButton";
import OnOff from "../controls/OnOff";
import type {PanelProps} from "../controls/panel";
import {fileTitle} from "../courage";
import type {OptionValue, Plugin, PluginAbout, PluginTool, Send} from "../state/protocol";
import {useGoTo, useLatest, usePlace} from "../state/store";
import {behaviorKey, behaviorsOf, pluginPlace, systemOf} from "./plugins";
import {keyOf, ModuleReason} from "./ModuleCard";
import PropertyRows from "./PropertyRows";

interface PageProps {
  plugin: Plugin;
  about: PluginAbout;
  onChange: (part: Partial<Plugin>) => void;
  send: Send;
}

function Behaviors({plugin, builtIn, send}: {plugin: string; builtIn: boolean; send: Send}) {
  const {scripts} = useLatest("files");
  const {selected} = useLatest("state");
  const behaviors = behaviorsOf(scripts, plugin);
  if (behaviors.length === 0) return null;
  return (
    <div className="item-fields">
      <span className="form-title">Behaviors</span>
      <span className="quiet">Select an actor, then give it one of these</span>
      {behaviors.map(({stage, name}) => (
        <div key={name} className="value">
          <Icon name="script" size={13} color={COLORS.actor} />
          <span className="line-name">{fileTitle(name)}</span>
          <div className="grow" />
          {!builtIn && <button className="link" onClick={() => send({type: "openScript", stage, name})}>Code</button>}
          <button className="action" disabled={selected === null} onClick={() => send({type: "setScript", name: behaviorKey(plugin, name)})}>
            Use
          </button>
        </div>
      ))}
    </div>
  );
}

function Tool({tool, send}: {tool: PluginTool; send: Send}) {
  const {plugin, name, properties} = tool;
  const [values, setValues] = useState<Record<string, OptionValue>>({});
  const setValue = (key: string, value: OptionValue | null) => {
    const {[key]: _, ...others} = values;
    setValues(value === null ? others : {...others, [key]: value});
  };
  const usual = Object.fromEntries(properties.map((property) => [property.name, property.value]));
  return (
    <div className="item-fields">
      <span className="form-title">{fileTitle(name)}</span>
      <PropertyRows properties={properties} values={values} onChange={setValue} />
      <button className="action" onClick={() => send({type: "runPluginTool", plugin, name, values: {...usual, ...values}})}>
        <Icon name="add" size={12} />
        <span>Make</span>
      </button>
    </div>
  );
}

function PluginPage({plugin, about, onChange, send}: PageProps) {
  const {scripts} = useLatest("files");
  const {tools} = useLatest("plugins");
  const {name, on, values} = plugin;
  const system = systemOf(scripts, name);
  const setValue = (key: string, value: OptionValue | null) => {
    const {[key]: _, ...others} = values;
    onChange({values: value === null ? others : {...others, [key]: value}});
  };
  return (
    <div className="column grow">
      <div className="mod-header">
        <Icon name="add" size={18} color={COLORS.actor} />
        <div className="mod-about">
          <span className="strong line-name">{about.title}</span>
          <span className="quiet line-name">{about.builtIn ? "Built in" : [about.version, about.author && `by ${about.author}`].filter(Boolean).join(" ")}</span>
        </div>
        <div className="grow" />
        {about.builtIn ? (
          <button className="link" onClick={() => send({type: "copyFeature", name})}>Copy to my project</button>
        ) : (
          <>
            {(about.outdated || about.fromGit) && <button className="link" onClick={() => send({type: "updatePlugin", name})}>Update</button>}
            <button className="link" onClick={() => send({type: "removePlugin", name})}>Remove</button>
          </>
        )}
        {(!about.builtIn || system !== undefined) && (
          <>
            <span className="quiet">Use this</span>
            <OnOff on={on} onChange={(next) => onChange({on: next})} />
          </>
        )}
      </div>
      <div className="item-page">
        <div className="item-fields">
          <span className={about.problem === "" ? "quiet" : "problem"}>{about.problem || about.about}</span>
          {system !== undefined && <PropertyRows properties={system.properties} values={values} onChange={setValue} />}
        </div>
        {tools.filter((tool) => tool.plugin === name).map((tool) => <Tool key={tool.name} tool={tool} send={send} />)}
        <Behaviors plugin={name} builtIn={about.builtIn} send={send} />
      </div>
    </div>
  );
}

function UnusedModules({send}: {send: Send}) {
  const unused = useLatest("modules").filter(({state}) => state !== "ready" && state !== "missing");
  if (unused.length === 0) return null;
  return (
    <div className="unused-modules">
      <span className="form-title">Games not used</span>
      {unused.map((module) => (
        <div key={keyOf(module)} className="value">
          <span className="strong">{module.title}</span>
          <div className="module-about">
            <ModuleReason module={module} />
          </div>
          {module.state === "needsConsent" && <button className="action" onClick={() => send({type: "chooseModule"})}>Look at it</button>}
        </div>
      ))}
    </div>
  );
}

export default function PluginsPanel({height, send}: PanelProps) {
  const {plugins, about} = useLatest("plugins");
  const place = usePlace("plugins");
  const goTo = useGoTo();
  const at = Math.max(0, plugins.findIndex(({name}) => pluginPlace(name) === place));
  const shown = plugins[at];
  const pagesOf = (builtIn: boolean) =>
    plugins.map(({name, on}, index) =>
      about[index].builtIn === builtIn && (
        <div key={name} className={index === at ? "page on" : "page"} onClick={() => goTo(pluginPlace(name))}>
          <Icon name="add" size={13} color={on ? COLORS.actor : COLORS.quiet} />
          <span className="line-name">{about[index].title}</span>
          {about[index].outdated && <span className="quiet">Update</span>}
        </div>
      ),
    );
  return (
    <div className="plugins-panel" style={{height}}>
    <UnusedModules send={send} />
    <div className="settings grow">
      <div className="settings-pages">
        {pagesOf(false)}
        <span className="form-title">Built in</span>
        {pagesOf(true)}
        <div className="plugin-adds">
          <button className="action" onClick={() => send({type: "addPlugin"})}>
            <Icon name="add" size={12} />
            <span>Add from a folder</span>
          </button>
          <NameButton icon="open" title="Add from Git" hint="Address of the repository" onName={(address) => send({type: "downloadPlugin", address})} />
        </div>
      </div>
      {shown === undefined ? (
        <Empty icon="add" text="Plugins add systems and behaviors to your mod, such as grass that bends and lanterns that swing" height={height} />
      ) : (
        <PluginPage
          key={shown.name}
          plugin={shown}
          about={about[at]}
          send={send}
          onChange={(part) => send({type: "editPlugins", plugins: plugins.with(at, {...shown, ...part})})}
        />
      )}
    </div>
    </div>
  );
}
