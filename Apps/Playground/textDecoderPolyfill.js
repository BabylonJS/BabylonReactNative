import {TextDecoder} from '@exodus/bytes/encoding.js';

if (typeof global.TextDecoder === 'undefined') {
  global.TextDecoder = TextDecoder;
}
