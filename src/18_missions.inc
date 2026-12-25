#include "18_missions/01_cast.inc"  // the people in the story: looks, walking
#include "18_missions/02_rival_drivers_and_race_state.inc"  // struct Driver, struct Race
#include "18_missions/03_job_list.inc"  // the twelve jobs, places, stock and routes, as tables
#include "18_missions/03a_melbourne_quests.inc"  // the eight quests of Melbourne, as a table
#include "18_missions/03b_job_tools.inc"  // struct JobTools: what scripts and offers say to a player and ask about him
#include "18_missions/03c_made_jobs.inc"  // struct MadeJob: a job that a level has added
#include "18_missions/04_mission_toolkit.inc"  // struct Job begins: the state of one job, its cars and people
#include "18_missions/05_race_running.inc"  // inside struct Job: gates, rivals, standings
#include "18_missions/06_scenes.inc"  // struct Job ends: talking scenes
#include "18_missions/06a_missions.inc"  // struct Missions: what belongs to the city
#include "18_missions/06c_level_jobs.inc"  // what a level changes about the jobs, and whether they can still be done
#include "18_missions/06d_needed_houses.inc"  // which buildings a level must leave alone
#include "18_missions/06b_job_life.inc"  // Job: begin, pass, fail
#include "18_missions/07_job_scripts.inc"  // Job::script: the twelve jobs, one switch
#include "18_missions/08_side_work.inc"  // Job: cab fares, police work, races, laps, tricks. Missions: export list
#include "18_missions/08a_melbourne_scripts.inc"  // the quests of Melbourne: what the seed decides, offers, the stages
#include "18_missions/08b_made_jobs.inc"  // jobs that a level adds: offers, the kinds of stages
#include "18_missions/09_offers_and_tick.inc"  // Missions: job offers, idle time, step. Job::work
#include "18_missions/10_jobs_together.inc"  // several players in one job: asking everybody, the countdown, the crew
#include "18_missions/11_races_together.inc"  // several players: races, everybody for himself
