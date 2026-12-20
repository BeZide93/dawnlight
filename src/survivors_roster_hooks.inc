    PRE(RosterMFAction,before_dynalfos_action); POST(RosterMFAction,after_dynalfos_action);
    PRE(RosterMF,before_dynalfos_readiness);
    if (!uses_queued_colliders()) { PRE(RosterTargets,before_roster_targets); }
    PRE(RosterSFAction,before_stalfos_action); POST(RosterSFAction,after_stalfos_action);
    PRE(RosterSF,before_stalfos_readiness);
    if (!uses_queued_colliders()) { PRE(RosterTargets,before_elite_attack_scale); }
    if (!uses_queued_colliders()) { PRE(RosterTargets,before_boss_ball_collision); }
    PRE(SurvivorsProcess,before_elite_scale_scope); POST(SurvivorsProcess,after_elite_scale_scope);
    POST(SurvivorsEliteDistance,after_elite_melee_distance);
    PRE(SurvivorsEnemySpeed,before_elite_attack_motion);
    PRE(RosterGibdoCry,before_roster_cry);
    PRE(RosterTT,before_roster_native_damage); PRE(RosterDN,before_roster_native_damage);
    PRE(RosterMM,before_roster_native_damage); PRE(RosterMMArmor,before_roster_native_damage);
    PRE(RosterGE,before_roster_native_damage); PRE(RosterKR,before_roster_native_damage);
    PRE(RosterCR,before_roster_native_damage); PRE(RosterBS,before_roster_native_damage);
    PRE(RosterGI,before_roster_native_damage);
    PRE(RosterSF,before_roster_native_damage); PRE(RosterFS,before_roster_native_damage);
    PRE(RosterBU,before_roster_native_damage); PRE(RosterSM,before_roster_native_damage);
    PRE(RosterMF,before_roster_native_damage); PRE(RosterGG,before_roster_native_damage);
    PRE(RosterTN,before_boss_tn_damage);
    PRE(RosterShell,before_roster_shell);
    PRE(RosterTTSearch,before_roster_search);
    PRE(RosterBubbleSearch,before_roster_bubble_search);
    PRE(RosterDD,before_roster_native_damage); PRE(RosterSH,before_roster_native_damage);
    PRE(RosterRDY,before_roster_native_damage); PRE(RosterS1,before_roster_native_damage);
    PRE(RosterYK,before_roster_native_damage);
    PRE(RosterDDSearch,before_roster_dd_search); PRE(RosterRDYSearch,before_roster_rdy_search);
    PRE(RosterYKSearch,before_roster_yk_search); PRE(RosterS1Search,before_roster_s1_search);
    PRE(RosterRDYAction,before_roster_rdy_action);
    PRE(RosterYCAction,before_roster_yc_action);
    PRE(RosterHeadAction,before_roster_head_action); PRE(RosterHandAction,before_roster_hand_action);
    POST(RosterHandCollision,after_roster_hand_collision);
    PRE(RosterHeadCreate,before_roster_head_create); POST(RosterHeadCreate,after_roster_head_create);
    PRE(RosterHeadCleared,before_roster_head_cleared); PRE(RosterHeadZone,before_roster_head_zone);
    PRE(SurvivorsProcess,before_roster_time); POST(SurvivorsProcess,after_roster_time);

    PRE(SurvivorsProcess,before_boss_scope); POST(SurvivorsProcess,after_boss_scope);
    PRE(RosterRDB,before_roster_native_damage); PRE(RosterVA,before_roster_native_damage);
    PRE(RosterYMB,before_roster_native_damage); PRE(RosterPZ,before_roster_native_damage);
    PRE(RosterTH,before_roster_native_damage); PRE(RosterGND,before_roster_native_damage);
    PRE(RosterYC,before_roster_native_damage); PRE(RosterHeadDamage,before_roster_native_damage);
    PRE(BossRDBAction,before_boss_rdb); PRE(BossTHAction,before_boss_th);
    PRE(BossGNDExecute,before_boss_gnd_execute); PRE(BossVAAction,before_boss_va);
    POST(BossVAAction,after_death_sword_magic_launch);
    PRE(BossYMBAction,before_boss_ymb); PRE(BossZeldaAction,before_boss_hzelda); POST(BossZeldaAction,after_boss_hzelda);
    POST(BossZeldaTriangle,after_boss_hzelda_triangle);
    PRE(BossPZAction,before_boss_pz); POST(BossPZAttack,after_boss_pz_attack);
    PRE(BossYMBWater,before_boss_camera); PRE(BossYMBGround,before_boss_camera); PRE(BossYMBCamera,before_boss_camera);
    PRE(BossRDBCamera,before_boss_camera); PRE(BossTHCamera,before_boss_camera);
    PRE(BossZeldaCamera,before_boss_camera); PRE(BossGNDCamera,before_boss_camera);
    PRE(BossSwitchOn,before_boss_story_write); PRE(BossSwitchOff,before_boss_story_write);
    PRE(BossZoneOn,before_boss_story_write); PRE(BossZoneOff,before_boss_story_write);
    PRE(BossSaveSwitch,before_boss_story_write); PRE(BossLighting,before_boss_story_write);
    PRE(SurvivorsEnemyArrow,before_boss_summon);
    PRE(BossPZBulletCreate,before_boss_pz_bullet);
    PRE(RosterHeadMove,before_roster_head_move); PRE(RosterHeadHover,before_roster_head_hover);
    PRE(RosterHeadTrap,before_boss_camera);
    PRE(BossTNChange,before_boss_tn_change); PRE(BossTNArea,before_boss_tn_area);
    PRE(BossTHSpin,before_boss_th_spin); POST(BossTHSpin,after_boss_th_spin);

    PRE(BossTNThrow,before_boss_tn_throw); POST(BossTNThrowCollision,after_boss_tn_throw_collision);
    PRE(BossCarrierRide,before_boss_carrier_ride); POST(BossCarrierRide,after_boss_carrier_ride);
    PRE(BossGNDCharge,before_boss_gnd_charge);
    POST(BossYMBAction,after_boss_ymb_move);

    POST(BossTNThrow,after_boss_sword_throw);
    PRE(SurvivorsEnemyArrow,before_boss_rider_arrow);
    PRE(RosterWB,before_roster_native_damage);
    PRE(BossBullboAction,before_bullbo_action);
    POST(BossBullboWait,after_bullbo_field_move); POST(BossBullboRun,after_bullbo_field_move);
    PRE(BossBullboRider,before_bullbo_rider);
    PRE(SurvivorsBulblinHit,before_bullbo_rider_damage);
    if (!uses_queued_colliders()) { PRE(RosterTargets,before_field_boss_targets); }
    PRE(BossGGAction,before_aeralfos_action); POST(BossGGAction,after_aeralfos_action);
    PRE(BossGGFlightAttack,before_aeralfos_air_attack);
    PRE(BossGGMatrix,before_aeralfos_matrix);
    POST(BossRDBAction,after_boss_rdb);
