import type { HostComponent } from 'react-native';
import EngineViewNativeComponent, { Commands, NativeProps } from './spec/EngineViewNativeComponent';

declare const global: any;

export type NativeEngineViewProps = NativeProps;

// Cache the host component globally so that registering it twice (e.g. when multiple copies of this package are bundled) does not fail.
export const NativeEngineView: HostComponent<NativeEngineViewProps> =
    global['EngineView'] || (global['EngineView'] = EngineViewNativeComponent);

export const NativeEngineViewCommands = Commands;
