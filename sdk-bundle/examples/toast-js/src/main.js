const rows = ['plain','leading','label','symbol','both','custom','wrap','overflow'];
const h = {};
for (const id of ['page','back','navigation-icon','bar-title','status',...rows]) h[id] = DeskTile.byId(id);
const language = DeskTile.createI18n('locales/catalog.json');
const t = key => language.t(key);
let pending = 0;
function status(key) { DeskTile.setText(h.status, 0, t(key)); }
function labels() {
    DeskTile.setText(h['bar-title'], 0, t('name'));
    DeskTile.setText(h.back, 1, t('back'));
    for (const row of rows) DeskTile.setText(h[row], 0, t(row));
    status(pending ? 'waiting' : 'ready');
}
function enter() {
    labels();
    const launch = DeskTile.launchInfo();
    if (launch) DeskTile.setNumber(h['navigation-icon'], 3, launch.exitIcon);
    DeskTile.present(h.page);
}
function onLanguageChanged(locale) { language.select(locale); labels(); }
function onEvent(event, target) {
    if (event !== 0) return;
    if (target === h.back) { DeskTile.exit(); return; }
    const row = rows.find(id => h[id] === target);
    if (!row) return;
    const samples = {
        plain: ['saved'],
        leading: ['done', {leading:'check'}],
        label: ['deleted', {label:t('undo')}],
        symbol: ['sync', {icon:'refresh'}],
        both: ['deleted', {leading:'delete', label:t('undo')}],
        custom: ['agenda', {leading:'assets/desktopcalendar.dti', icon:'assets/refresh.dti'}],
        wrap: ['long', {leading:'info'}],
        overflow: ['extra', {leading:'info', icon:'open'}]
    };
    if (pending) DeskTile.cancelRequest(pending);
    const [key, options] = samples[row];
    const request = DeskTile.showToast(t(key), options);
    pending = request > 0 ? request : 0;
    status(pending ? 'waiting' : 'failed');
}
function onRequestComplete(id, result, payload) {
    if (!pending || id !== pending) return;
    pending = 0;
    if (result !== 0) { status('failed'); return; }
    status(DeskTile.platformResult(payload).action ? 'accepted' : 'dismissed');
}
function update() {}
function leave() { pending = 0; }
