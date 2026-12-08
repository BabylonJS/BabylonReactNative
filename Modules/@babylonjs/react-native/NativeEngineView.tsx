import type { HostComponent } from 'react-native';
import type { NativeCommands, NativeProps } from './spec/EngineViewNativeComponent';

declare const global: any;

export type NativeEngineViewProps = NativeProps;

type EngineViewSpec = typeof import('./spec/EngineViewNativeComponent');

const engineViewSpec: EngineViewSpec =
    global['EngineViewSpec'] || (global['EngineViewSpec'] = require('./spec/EngineViewNativeComponent'));

export const NativeEngineView: HostComponent<NativeEngineViewProps> = engineViewSpec.default;

export const NativeEngineViewCommands: NativeCommands = engineViewSpec.Commands;
