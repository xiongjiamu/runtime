export const EVENT_KINDS = Object.freeze({
  USER_PROMPT_SUBMIT: 'user.prompt.submit',
  SESSION_COMPACT_BEFORE: 'session.compact.before',
  SESSION_COMPACT_AFTER: 'session.compact.after',
});

export const TOOL_NAMES = Object.freeze([
  'bash',
  'edit',
  'write',
  'multiedit',
  'apply_patch',
  'read',
  'grep',
  'glob',
  'skill',
]);
