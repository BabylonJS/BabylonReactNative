import type { TurboModule } from 'react-native';
import { TurboModuleRegistry } from 'react-native';

// This module is created by Babylon React Native, and is only used to bootstrap the JSI object creation.
// It is a TurboModule on the New Architecture and a legacy native module on the Old Architecture.
export interface Spec extends TurboModule {
    initialize(): Promise<void>;
    resetView(): Promise<void>;
}

export default TurboModuleRegistry.get<Spec>('BabylonModule');
