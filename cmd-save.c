/**************************************************************
***************************************************************
*** 
***   cmd-save.c
***
***   Jason Olejarz
***   2011-03-09
***
***   This file contains commands for setting up postprocessing.
***
***************************************************************
**************************************************************/

void cmd_fbr()
{
	short int save_index=arg_short_int[0];
	short int data_index_parameters=arg_short_int[1];
	short int data_index_number_of_blinker_regions=arg_short_int[2];
	short int data_index_volume_of_blinker_regions=arg_short_int[3];
	int num=arg_int[0];

	struct save_final_blinkers_data finalblinkersdata;

	finalblinkersdata.data_index_parameters=data_index_parameters;
	finalblinkersdata.data_index_number_of_blinker_regions=data_index_number_of_blinker_regions;
	finalblinkersdata.data_index_volume_of_blinker_regions=data_index_volume_of_blinker_regions;
	finalblinkersdata.size=num;
	save_final_blinkers(command_insert, &finalblinkersdata, data, data_parameters, data_num);

	list_insert(save, save_index, save_final_blinkers, save_num);

	return;
}


void cmd_fcl()
{
	short int save_index=arg_short_int[0];
	short int data_index_parameters=arg_short_int[1];
	short int data_index_number_of_clusters=arg_short_int[2];
	short int data_index_genus=arg_short_int[3];
	int num=arg_int[0];
	
	struct save_final_clusters_data finalclustersdata;

	finalclustersdata.data_index_parameters=data_index_parameters;
	finalclustersdata.data_index_number_of_clusters=data_index_number_of_clusters;
	finalclustersdata.data_index_genus=data_index_genus;
	finalclustersdata.size=num;
	save_final_clusters(command_insert, &finalclustersdata, data, data_parameters, data_num);
	
	list_insert(save, save_index, save_final_clusters, save_num);
	
	return;
}

void cmd_fcorr()
{
	short int save_index=arg_short_int[0];
	short int data_index_parameters=arg_short_int[1];
	short int data_index_distance=arg_short_int[2];
	short int data_index_temp=arg_short_int[3];
	short int data_index_corr_func=arg_short_int[4];
	short int data_index_corr_length=arg_short_int[5];
	short int data_index_wavenumber=arg_short_int[6];
	short int data_index_temp_struct_fact_real=arg_short_int[7];
	short int data_index_temp_struct_fact_imaginary=arg_short_int[8];
	short int data_index_temp_struct_fact_magnitude=arg_short_int[9];
	short int data_index_struct_fact_real=arg_short_int[10];
	short int data_index_struct_fact_imaginary=arg_short_int[11];
	short int data_index_struct_fact_magnitude=arg_short_int[12];
	int num=arg_int[0];
	
	struct save_final_corr_data finalcorrdata;

	finalcorrdata.data_index_parameters=data_index_parameters;
	finalcorrdata.data_index_distance=data_index_distance;
	finalcorrdata.data_index_temp=data_index_temp;
	finalcorrdata.data_index_corr_func=data_index_corr_func;
	finalcorrdata.data_index_corr_length=data_index_corr_length;
	finalcorrdata.data_index_wavenumber=data_index_wavenumber;
	finalcorrdata.data_index_temp_struct_fact_real=data_index_temp_struct_fact_real;
	finalcorrdata.data_index_temp_struct_fact_imaginary=data_index_temp_struct_fact_imaginary;
	finalcorrdata.data_index_temp_struct_fact_magnitude=data_index_temp_struct_fact_magnitude;
	finalcorrdata.data_index_struct_fact_real=data_index_struct_fact_real;
	finalcorrdata.data_index_struct_fact_imaginary=data_index_struct_fact_imaginary;
	finalcorrdata.data_index_struct_fact_magnitude=data_index_struct_fact_magnitude;
	finalcorrdata.size=num;
	save_final_corr(command_insert, &finalcorrdata, data, data_parameters, data_num);
	
	list_insert(save, save_index, save_final_corr, save_num);
	
	return;
}

void cmd_fcorr3d()
{
	short int save_index=arg_short_int[0];
	short int data_index_parameters=arg_short_int[1];
	short int data_index_corr_func=arg_short_int[2];
	short int data_index_struct_fact_real=arg_short_int[3];
	short int data_index_struct_fact_imaginary=arg_short_int[4];
	short int data_index_struct_fact=arg_short_int[5];
	short int data_index_corr_func_minus_m_avg_sq=arg_short_int[6];
	short int data_index_struct_fact_real_minus_m_avg_sq=arg_short_int[7];
	short int data_index_struct_fact_imaginary_minus_m_avg_sq=arg_short_int[8];
	short int data_index_struct_fact_minus_m_avg_sq=arg_short_int[9];
	int num=arg_int[0];
	
	struct save_final_corr_3d_data finalcorr3ddata;

	finalcorr3ddata.data_index_parameters=data_index_parameters;
	finalcorr3ddata.data_index_corr_func=data_index_corr_func;
	finalcorr3ddata.data_index_struct_fact_real=data_index_struct_fact_real;
	finalcorr3ddata.data_index_struct_fact_imaginary=data_index_struct_fact_imaginary;
	finalcorr3ddata.data_index_struct_fact=data_index_struct_fact;
	finalcorr3ddata.data_index_corr_func_minus_m_avg_sq=data_index_corr_func_minus_m_avg_sq;
	finalcorr3ddata.data_index_struct_fact_real_minus_m_avg_sq=data_index_struct_fact_real_minus_m_avg_sq;
	finalcorr3ddata.data_index_struct_fact_imaginary_minus_m_avg_sq=data_index_struct_fact_imaginary_minus_m_avg_sq;
	finalcorr3ddata.data_index_struct_fact_minus_m_avg_sq=data_index_struct_fact_minus_m_avg_sq;
	finalcorr3ddata.size=num;
	save_final_corr_3d(command_insert, &finalcorr3ddata, data, data_parameters, data_num);
	
	list_insert(save, save_index, save_final_corr_3d, save_num);
	
	return;
}

void cmd_fe()
{
	short int save_index=arg_short_int[0];
	short int data_index_parameters=arg_short_int[1];
	short int data_index_final_energy=arg_short_int[2];
	int num=arg_int[0];
	
	struct save_final_energy_data finalenergydata;

	finalenergydata.data_index_parameters=data_index_parameters;
	finalenergydata.data_index_final_energy=data_index_final_energy;
	finalenergydata.size=num;
	save_final_energy(command_insert, &finalenergydata, data, data_parameters, data_num);

	list_insert(save, save_index, save_final_energy, save_num);
	
	return;
}

void cmd_fedrop()
{
	short int save_index=arg_short_int[0];
	short int data_index_parameters=arg_short_int[1];
	short int data_index_location_x=arg_short_int[2];
	short int data_index_location_y=arg_short_int[3];
	short int data_index_location_z=arg_short_int[4];
	short int data_index_sign=arg_short_int[5];
	int num=arg_int[0];
	
	struct save_final_energy_drop_data finalenergydropdata;

	finalenergydropdata.data_index_parameters=data_index_parameters;
	finalenergydropdata.data_index_location_x=data_index_location_x;
	finalenergydropdata.data_index_location_y=data_index_location_y;
	finalenergydropdata.data_index_location_z=data_index_location_z;
	finalenergydropdata.data_index_sign=data_index_sign;
	finalenergydropdata.size=num;
	save_final_energy_drop(command_insert, &finalenergydropdata, data, data_parameters, data_num);

	list_insert(save, save_index, save_final_energy_drop, save_num);
	
	return;
}

void cmd_fm()
{
	short int save_index=arg_short_int[0];
	short int data_index_parameters=arg_short_int[1];
	short int data_index_final_mag=arg_short_int[2];
	int num=arg_int[0];
	
	struct save_final_mag_data finalmagdata;

	finalmagdata.data_index_parameters=data_index_parameters;
	finalmagdata.data_index_final_mag=data_index_final_mag;
	finalmagdata.size=num;
	save_final_mag(command_insert, &finalmagdata, data, data_parameters, data_num);

	list_insert(save, save_index, save_final_mag, save_num);
	
	return;
}

void cmd_fmabs()
{
	short int save_index=arg_short_int[0];
	short int data_index_parameters=arg_short_int[1];
	short int data_index_final_mag=arg_short_int[2];
	int num=arg_int[0];
	
	struct save_final_mag_abs_data finalmagabsdata;

	finalmagabsdata.data_index_parameters=data_index_parameters;
	finalmagabsdata.data_index_final_mag=data_index_final_mag;
	finalmagabsdata.size=num;
	save_final_mag_abs(command_insert, &finalmagabsdata, data, data_parameters, data_num);

	list_insert(save, save_index, save_final_mag_abs, save_num);
	
	return;
}

void cmd_fs()
{
	short int save_index=arg_short_int[0];
	short int data_index_parameters=arg_short_int[1];
	short int data_index_final_steps=arg_short_int[2];
	int num=arg_int[0];
	
	struct save_final_steps_data finalstepsdata;

	finalstepsdata.data_index_parameters=data_index_parameters;
	finalstepsdata.data_index_final_steps=data_index_final_steps;
	finalstepsdata.size=num;
	save_final_steps(command_insert, &finalstepsdata, data, data_parameters, data_num);

	list_insert(save, save_index, save_final_steps, save_num);
	
	return;
}

void cmd_ft()
{
	short int save_index=arg_short_int[0];
	short int data_index_parameters=arg_short_int[1];
	short int data_index_final_time=arg_short_int[2];
	int num=arg_int[0];
	
	struct save_final_time_data finaltimedata;

	finaltimedata.data_index_parameters=data_index_parameters;
	finaltimedata.data_index_final_time=data_index_final_time;
	finaltimedata.size=num;
	save_final_time(command_insert, &finaltimedata, data, data_parameters, data_num);

	list_insert(save, save_index, save_final_time, save_num);
	
	return;
}

void cmd_incT()
{
	short int save_index=arg_short_int[0];
	short int data_index_parameters=arg_short_int[1];
	double increment=arg_double[0];
	
	struct save_increment_T_data incrementTdata;

	incrementTdata.data_index_parameters=data_index_parameters;
	incrementTdata.increment=increment;
	save_increment_T(command_insert, &incrementTdata, data, data_parameters, data_num);

	list_insert(save, save_index, save_increment_T, save_num);
	
	return;
}

void cmd_perc()
{
	short int save_index=arg_short_int[0];
	short int data_index_parameters=arg_short_int[1];
	short int data_index_max_perc=arg_short_int[2];
	short int data_index_perc_x=arg_short_int[3];
	short int data_index_perc_y=arg_short_int[4];
	short int data_index_perc_z=arg_short_int[5];
	short int data_index_equilibrium=arg_short_int[6];
	int num=arg_int[0];
	
	struct save_perc_data percdata;
	
	percdata.data_index_parameters=data_index_parameters;
	percdata.data_index_max_perc=data_index_max_perc;
	percdata.data_index_perc_x=data_index_perc_x;
	percdata.data_index_perc_y=data_index_perc_y;
	percdata.data_index_perc_z=data_index_perc_z;
	percdata.data_index_equilibrium=data_index_equilibrium;
	percdata.size=num;
	save_percolation(command_insert, &percdata, data, data_parameters, data_num);
	
	list_insert(save, save_index, save_percolation, save_num);
	
	return;
}

void cmd_svseed()
{
	short int save_index=arg_short_int[0];
	short int data_index_rng=arg_short_int[1];
	short int data_index_low=arg_short_int[2];
	short int data_index_high=arg_short_int[3];
	int num=arg_int[0];
	
	struct save_seed_data seeddata;

	seeddata.data_index_rng=data_index_rng;
	seeddata.data_index_low=data_index_low;
	seeddata.data_index_high=data_index_high;
	seeddata.size=num;
	save_seed(command_insert, &seeddata, data, data_parameters, data_num);

	list_insert(save, save_index, save_seed, save_num);
	
	return;
}

