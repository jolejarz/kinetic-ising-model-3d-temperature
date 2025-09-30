/**************************************************************
***************************************************************
*** 
***   cmd-run.c
***
***   Jason Olejarz
***   2011-01-25
***
***   This file contains the command for running the simulations.
***
***************************************************************
**************************************************************/

void cmd_run14()
{
	// If this is the master process, do not do any calculation.
//	int rank;
//	int size;
//	MPI_Comm_rank(MPI_COMM_WORLD, &rank);
//	MPI_Comm_size(MPI_COMM_WORLD, &size);
//	if (rank==0 && size>1) return;
	
	short int parameters_data_index=arg_short_int[0];
	short int set_arrays=arg_short_int[1];
	
	struct run_parameters *parameters;
	int *parameters_size;

	if (data_input(data, data_parameters, &parameters, &parameters_size, parameters_data_index, data_num)==1) return result_error;

	int i;

	if ((parameters->temp)>0)
	{
		for (i=0; i<14; i++)
		{
			parameters->prob[i]=1/(double)(1+exp((2*(parameters->bias)*(2*(i%2)-1)+4*(3-i/2))/(parameters->temp)));
		}
	}
	else
	{
		for (i=0; i<6; i++)
		{
			parameters->prob[i]=0;
			parameters->prob[i+8]=1;
		}

		if ((parameters->bias)>0)
		{
			parameters->prob[6]=1;
			parameters->prob[7]=0;
		}
		else if ((parameters->bias)<0)
		{
			parameters->prob[6]=0;
			parameters->prob[7]=1;
		}
		else
		{
			parameters->prob[6]=0.5;
			parameters->prob[7]=0.5;
		}
	}

	calc(loop, step, save, loop_num, step_num, save_num, data_num, data, data_parameters, run14, parameters, set_arrays);

	return;
}

void cmd_run7()
{
	// If this is the master process, do not do any calculation.
//	int rank;
//	int size;
//	MPI_Comm_rank(MPI_COMM_WORLD, &rank);
//	MPI_Comm_size(MPI_COMM_WORLD, &size);
//	if (rank==0 && size>1) return;
	
	short int parameters_data_index=arg_short_int[0];
	short int set_arrays=arg_short_int[1];
	
	struct run_parameters *parameters;
	int *parameters_size;

	if (data_input(data, data_parameters, &parameters, &parameters_size, parameters_data_index, data_num)==1) return result_error;

	calc(loop, step, save, loop_num, step_num, save_num, data_num, data, data_parameters, run7, parameters, set_arrays);

	return;
}

void cmd_run7F()
{
	// If this is the master process, do not do any calculation.
//	int rank;
//	int size;
//	MPI_Comm_rank(MPI_COMM_WORLD, &rank);
//	MPI_Comm_size(MPI_COMM_WORLD, &size);
//	if (rank==0 && size>1) return;
	
	short int parameters_data_index=arg_short_int[0];
	short int set_arrays=arg_short_int[1];
	
	struct run_parameters *parameters;
	int *parameters_size;

	if (data_input(data, data_parameters, &parameters, &parameters_size, parameters_data_index, data_num)==1) return result_error;

	calc(loop, step, save, loop_num, step_num, save_num, data_num, data, data_parameters, run7F, parameters, set_arrays);

	return;
}

void cmd_run7_2d()
{
	// If this is the master process, do not do any calculation.
//	int rank;
//	int size;
//	MPI_Comm_rank(MPI_COMM_WORLD, &rank);
//	MPI_Comm_size(MPI_COMM_WORLD, &size);
//	if (rank==0 && size>1) return;
	
	short int parameters_data_index=arg_short_int[0];
	short int set_arrays=arg_short_int[1];
	
	struct run_parameters *parameters;
	int *parameters_size;

	if (data_input(data, data_parameters, &parameters, &parameters_size, parameters_data_index, data_num)==1) return result_error;

	calc(loop, step, save, loop_num, step_num, save_num, data_num, data, data_parameters, run7_2d, parameters, set_arrays);

	return;
}

