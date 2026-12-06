// Unreal calls only these named rules. Coordinates and all save data use metres.
(() => {
    let state, valley;
    const api = {
        lifeMeta() {
            return {items:Life.items, recipes:Life.recipes, skills:Life.skills,
                achievements:Life.achievements, notes:LifeBook.notes, animals:Life.animalNames,
                seasons:Life.seasonNames, weather:Life.weatherNames};
        },
        lifeStart(raw) {
            state = (raw && Life.restore(raw)) || Life.create();
            valley = Life.world(state);
            return valley;
        },
        lifeCanContinue(raw) {
            const previous = Life.restore(raw);
            return !!previous && previous.status === 'playing';
        },
        lifeSave() { return JSON.stringify(state); },
        lifeSetSolids(solids) { valley.solids=solids; },
        lifeVehicleAction(id,part) { return FleetRules.action(state,valley,id,part); },
        lifeItemAction(command,id) { return FleetRules.item(state,valley,command,id); },
        lifeTick(forward, strafe, yaw, sprint, crouch, seconds, handbrake=false) {
            if (seconds === undefined) { seconds = crouch; crouch = false; }
            Life.step(state, valley, {forward, strafe, yaw, sprint, crouch,handbrake}, seconds);
        },
        lifeSnapshot() {
            return {state, objective:Life.objective(state,valley), near:Life.near(state,valley),
                    actions:Life.actions(state,valley)};
        },
        lifeAction(kind, id) {
            switch(kind) {
                case 'interact': return Life.interact(state,valley,id || undefined);
                case 'craft': return Life.craft(state,valley,id);
                case 'use': return Life.use(state,valley,id);
                case 'learn': return Life.learn(state,id);
                case 'skill': return Life.skill(state,valley,id);
                default: return {ok:false, message:'Неизвестное действие.'};
            }
        },
        lifeRecipes() {
            return Life.recipes.map(r => ({id:r.id,info:Life.craftable(state,valley,r.id)}));
        }
    };
    globalThis.alderDispatch = function(name, raw) {
        if (!Object.hasOwn(api, name)) throw new Error('Unknown game rule: ' + name);
        const value = api[name](...JSON.parse(raw));
        return JSON.stringify({value: value === undefined ? null : value});
    };
})();
