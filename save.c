/**************************************************************
***************************************************************
*** 
***   save.c
***
***   Jason Olejarz
***   2010-07-21
***
***   This file contains the routines used by 'calc' to save data after each run of 'evolve'.
***
***************************************************************
**************************************************************/

#include "includes.h"

short int save_final_blinkers(short int command, struct save_final_blinkers_data *command_data, void *data[], void *data_parameters[], short int data_size)
{
	static struct save_final_blinkers_data cmd_data;

	static short int data_index_parameters;
	static short int data_index_number_of_blinker_regions;
	static short int data_index_volume_of_blinker_regions;
	
	static double *number_of_blinker_regions;
	static struct save_final_blinkers_parameters *number_of_blinker_regions_parameters;

	static double *volume_of_blinker_regions;
	static struct save_final_blinkers_parameters *volume_of_blinker_regions_parameters;

	static struct run_parameters *p;
	static int *p_size;
	
	static int i, j, k, count, nxtimesnytimesnz;

	static int number_of_clusters;
	
	static int *lattice;
	static struct cluster_stats *cluster_list;
	static short int *cluster_spins;
	
	static unsigned long int rng_seed_backup;
	static unsigned long int rng_long_int_backup;
	static double rng_double_backup;

	static short int *spins_backup;
	static short int *state_backup;
	static int *map_backup[14];
	static int *index_backup[14];
	static double prob_backup[14];
	static int coordinate_backup;
	static short int move_backup;
	static unsigned long int steps_backup;
	static double time_backup;
	static double energy_backup;
	static int mag_backup;

	static short int *spins_plus_field;
	static short int *spins_minus_field;

	static short int *blinker_regions;

	static short int bias;

	static short int eligible_spins;

	static short int run_force;

	static int blinker_regions_count;
	static int total_blinker_size;

	switch (command)
	{
		case command_info: {printf("save_final_blinkers\n"); return result_continue;}
		case command_insert:
		{
			memcpy(&cmd_data, command_data, sizeof(struct save_final_blinkers_data));

			if (data_input(data, data_parameters, &p, &p_size, cmd_data.data_index_parameters, data_size)==1) return result_error;

			nxtimesnytimesnz=(p->xlen)*(p->ylen)*(p->zlen);

			lattice=(int*)malloc (sizeof(int)*nxtimesnytimesnz);
			cluster_list=(struct cluster_stats*)malloc (sizeof(struct cluster_stats)*nxtimesnytimesnz);
			cluster_spins=(short int*)malloc (sizeof(short int)*nxtimesnytimesnz);
			
			// Allocate memory.
			spins_backup=(short int*)malloc (sizeof(short int)*(p->xlen)*(p->ylen)*(p->zlen));
			state_backup=(short int*)malloc (sizeof(short int)*(p->xlen)*(p->ylen)*(p->zlen));
			for (i=0; i<14; i++)
			{
				map_backup[i]=(int*)malloc (sizeof(int)*(p->xlen)*(p->ylen)*(p->zlen));
				index_backup[i]=(int*)malloc (sizeof(int)*(1+(p->xlen)*(p->ylen)*(p->zlen)));
			}

			// These are used for storing the lattice after application of plus and minus bias fields.
			spins_plus_field=(short int*)malloc (sizeof(short int)*(p->xlen)*(p->ylen)*(p->zlen));
			spins_minus_field=(short int*)malloc (sizeof(short int)*(p->xlen)*(p->ylen)*(p->zlen));

			// This is used for saving the blinker regions.
			// A `0' value means that the lattice site is not part of a blinker region.
			// A `1' value means that the lattice site is part of a blinker region.
			blinker_regions=(short int*)malloc (sizeof(short int)*(p->xlen)*(p->ylen)*(p->zlen));

			return result_continue;
		}
		case command_begin:
		{
			if ((p->xlen)*(p->ylen)*(p->zlen)!=nxtimesnytimesnz)
			{
				nxtimesnytimesnz=(p->xlen)*(p->ylen)*(p->zlen);

				lattice=(int*)realloc (lattice, sizeof(int)*nxtimesnytimesnz);
				cluster_list=(struct cluster_stats*)realloc (cluster_list, sizeof(struct cluster_stats)*nxtimesnytimesnz);
				cluster_spins=(short int*)realloc (cluster_spins, sizeof(short int)*nxtimesnytimesnz);
			}
			
			if (data_output(data, data_parameters, &number_of_blinker_regions, &number_of_blinker_regions_parameters, cmd_data.size*sizeof(double), sizeof(struct save_final_blinkers_parameters), cmd_data.data_index_number_of_blinker_regions, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &volume_of_blinker_regions, &volume_of_blinker_regions_parameters, cmd_data.size*sizeof(double), sizeof(struct save_final_blinkers_parameters), cmd_data.data_index_volume_of_blinker_regions, data_size)==1) return result_error;
			
			number_of_blinker_regions_parameters->index=0;
			number_of_blinker_regions_parameters->size=0;
			
			volume_of_blinker_regions_parameters->index=0;
			volume_of_blinker_regions_parameters->size=0;
			
			return result_continue;
		}
		case command_delete:
		{
			free (cluster_spins);
			free (cluster_list);
			free (lattice);
			return result_continue;
		}
		case command_run:
		{
			// Backup all simulation data.
			memcpy (spins_backup, p->spins, sizeof(short int)*(p->xlen)*(p->ylen)*(p->zlen));
			memcpy (state_backup, p->state, sizeof(short int)*(p->xlen)*(p->ylen)*(p->zlen));
			for (i=0; i<14; i++)
			{
				memcpy (map_backup[i], p->map[i], sizeof(int)*(p->xlen)*(p->ylen)*(p->zlen));
				memcpy (index_backup[i], p->index[i], sizeof(int)*(1+(p->xlen)*(p->ylen)*(p->zlen)));
				prob_backup[i]=p->prob[i];
			}
			coordinate_backup=p->coordinate;
			move_backup=p->move;
			steps_backup=p->steps;
			time_backup=p->time;
			energy_backup=p->energy;
			mag_backup=p->mag;

			// Initialize this to `0'.
			memset (blinker_regions, 0, sizeof(short int)*(p->xlen)*(p->ylen)*(p->zlen));

			for (bias=0; bias<2; bias++)
			{
				run_force=0;

				eligible_spins=0;

				if (bias==0)
				{
					p->prob[6]=1;
					p->prob[7]=0;

					if (*(p->index[6])>0) eligible_spins++;

					if (eligible_spins>0) run_force=1;
				}
				else
				{
					p->prob[6]=0;
					p->prob[7]=1;

					if (*(p->index[7])>0) eligible_spins++;

					if (eligible_spins>0) run_force=1;
				}

				// Check if there are eligible spins.
				if (run_force==1)
				{
					// Backup the state of the random number generator.
					rng_seed_backup=(p->rng_struct)->seed;
					rng_long_int_backup=(p->rng_struct)->current_long_int;
					rng_double_backup=(p->rng_struct)->current_double;
					(p->rng_struct)->rng_backup();
					
					// Drive the system with a bias field.
					if (run14(	0,
							0,
							0,
							0,
							0,
							p,
							0)
						==result_error) return result_error;

					// Restore the state of the random number generator.
					(p->rng_struct)->seed=rng_seed_backup;
					(p->rng_struct)->current_long_int=rng_long_int_backup;
					(p->rng_struct)->current_double=rng_double_backup;
					(p->rng_struct)->rng_restore();
				}

				if (bias==0)
				{
					memcpy (spins_plus_field, p->spins, sizeof(short int)*(p->xlen)*(p->ylen)*(p->zlen));
				}
				else
				{
					memcpy (spins_minus_field, p->spins, sizeof(short int)*(p->xlen)*(p->ylen)*(p->zlen));

					for (i=0; i<nxtimesnytimesnz; i++)
					{
						if (*(spins_plus_field+i)!=*(spins_minus_field+i)) *(blinker_regions+i)=1;
					}
				}
			}
			
			// Restore the original lattice.
			memcpy (p->spins, spins_backup, sizeof(short int)*(p->xlen)*(p->ylen)*(p->zlen));
			memcpy (p->state, state_backup, sizeof(short int)*(p->xlen)*(p->ylen)*(p->zlen));
			for (i=0; i<14; i++)
			{
				memcpy (p->map[i], map_backup[i], sizeof(int)*(p->xlen)*(p->ylen)*(p->zlen));
				memcpy (p->index[i], index_backup[i], sizeof(int)*(1+(p->xlen)*(p->ylen)*(p->zlen)));
				p->prob[i]=prob_backup[i];
			}
			p->coordinate=coordinate_backup;
			p->move=move_backup;
			p->steps=steps_backup;
			p->time=time_backup;
			p->energy=energy_backup;
			p->mag=mag_backup;

			// Label the clusters.
			clusters (p, lattice, blinker_regions);

			// Get cluster statistics.
			cluster_stats (p, cluster_list, lattice, blinker_regions);

			// Initialize 'number_of_clusters'.
			number_of_clusters=0;
			
			// There must be at least one cluster.
			// 'number_of_clusters' gets incremented after each loop.
			blinker_regions_count=0;
			i=0;
			do
			{
				// Get the spins that are in the cluster.
				save_cluster_spins (p, cluster_spins, i, cluster_list, lattice);
				
				// Check if this is a blinker region.
				if ((cluster_list+number_of_clusters)->sign==1) blinker_regions_count++;

				// Increment 'number_of_clusters'.
				number_of_clusters++;
			}
			while (i<nxtimesnytimesnz-1 && (cluster_list+(++i))->number_of_spins>0);

			// Save the number of blinker regions.
			*(number_of_blinker_regions+(number_of_blinker_regions_parameters->index)++)=(double)blinker_regions_count;
			number_of_blinker_regions_parameters->size+=sizeof(double);

			total_blinker_size=0;
			for (i=0; i<nxtimesnytimesnz; i++)
			{
				if (*(blinker_regions+i)==1) total_blinker_size++;
			}

			// Save the volume of blinker regions.
			*(volume_of_blinker_regions+(volume_of_blinker_regions_parameters->index)++)=(double)total_blinker_size;
			volume_of_blinker_regions_parameters->size+=sizeof(double);

			return result_continue;
		}
		default: return result_continue;
	}
}

short int save_final_clusters(short int command, struct save_final_clusters_data *command_data, void *data[], void *data_parameters[], short int data_size)
{
	static struct save_final_clusters_data cmd_data;

	static short int data_index_parameters;
	static short int data_index_number_of_clusters;
	static short int data_index_genus;
	
	static double *cluster_count;
	static double *genus_array;

	static struct run_parameters *parameters;
	static int *parameters_size;
	
	static int i, count, nxtimesnytimesnz;

	static int number_of_clusters, genus;
	
	static int lowest_euler_characteristic;
	
	static int *lattice;
	static struct cluster_stats *cluster_list;
	static short int *cluster_spins;
	static struct cluster_topology cluster_topology;
	
	static struct save_final_clusters_parameters *clusters_parameters;
	static struct save_final_clusters_parameters *genus_parameters;
	
	switch (command)
	{
		case command_info: {printf("save_final_clusters\n"); return result_continue;}
		case command_insert:
		{
			memcpy(&cmd_data, command_data, sizeof(struct save_final_clusters_data));

			if (data_input(data, data_parameters, &parameters, &parameters_size, cmd_data.data_index_parameters, data_size)==1) return result_error;

			nxtimesnytimesnz=(parameters->xlen)*(parameters->ylen)*(parameters->zlen);

			lattice=(int*)malloc (sizeof(int)*nxtimesnytimesnz);
			cluster_list=(struct cluster_stats*)malloc (sizeof(struct cluster_stats)*nxtimesnytimesnz);
			cluster_spins=(short int*)malloc (sizeof(short int)*nxtimesnytimesnz);
			
			return result_continue;
		}
		case command_begin:
		{
			if ((parameters->xlen)*(parameters->ylen)*(parameters->zlen)!=nxtimesnytimesnz)
			{
				nxtimesnytimesnz=(parameters->xlen)*(parameters->ylen)*(parameters->zlen);

				lattice=(int*)realloc (lattice, sizeof(int)*nxtimesnytimesnz);
				cluster_list=(struct cluster_stats*)realloc (cluster_list, sizeof(struct cluster_stats)*nxtimesnytimesnz);
				cluster_spins=(short int*)realloc (cluster_spins, sizeof(short int)*nxtimesnytimesnz);
			}
			
			if (data_output(data, data_parameters, &cluster_count, &clusters_parameters, cmd_data.size*sizeof(double), sizeof(struct save_final_clusters_parameters), cmd_data.data_index_number_of_clusters, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &genus_array, &genus_parameters, cmd_data.size*sizeof(double), sizeof(struct save_final_clusters_parameters), cmd_data.data_index_genus, data_size)==1) return result_error;
			
			clusters_parameters->index=0;
			clusters_parameters->size=0;
			
			genus_parameters->index=0;
			genus_parameters->size=0;
			
			return result_continue;
		}
		case command_delete:
		{
			free (cluster_spins);
			free (cluster_list);
			free (lattice);
			return result_continue;
		}
		case command_run:
		{
			// Label the clusters.
			clusters (parameters, lattice, parameters->spins);

			// Get cluster statistics.
			cluster_stats (parameters, cluster_list, lattice, parameters->spins);

			// The lowest Euler characteristic among all the clusters is used to find
			// the genus of the lattice.
			//
			//     genus = 1 - (lowest Euler characteristic) / 2
			//
			
			// Initialize 'lowest_euler_characteristic'.			
			lowest_euler_characteristic=0;
			
			// Initialize 'number_of_clusters'.
			number_of_clusters=0;
			
			// There must be at least one cluster.
			// 'number_of_clusters' gets incremented after each loop.
			i=0;
			do
			{
				// Get the spins that are in the cluster.
				save_cluster_spins (parameters, cluster_spins, i, cluster_list, lattice);
				
				// Get the topology of the cluster.
				topology_periodic_bc (parameters, &cluster_topology, cluster_spins);
				
				// Update 'lowest_euler_characteristic'.
				if (cluster_topology.euler_characteristic<lowest_euler_characteristic) lowest_euler_characteristic=cluster_topology.euler_characteristic;
				
				// Increment 'number_of_clusters'.
				number_of_clusters++;
			}
			while (i<nxtimesnytimesnz-1 && (cluster_list+(++i))->number_of_spins>0);

			// Determine the genus.
			genus=1-lowest_euler_characteristic/2;

			// Save the number of clusters.
			*(cluster_count+(clusters_parameters->index)++)=(double)number_of_clusters;
			clusters_parameters->size+=sizeof(double);

			// Save the genus.
			*(genus_array+(genus_parameters->index)++)=(double)genus;
			genus_parameters->size+=sizeof(double);

			return result_continue;
		}
		default: return result_continue;
	}
}

short int save_final_corr(short int command, struct save_final_corr_data *command_data, void *data[], void *data_parameters[], short int data_size)
{
	static struct save_final_corr_data cmd_data;

	static int nxtimesnytimesnz;
	
	static double *distance;
	static double *temp;
	static double *corr_func;
	static double *corr_length;
	static double *wavenumber;
	static double *temp_struct_fact_real;
	static double *temp_struct_fact_imaginary;
	static double *temp_struct_fact_magnitude;
	static double *struct_fact_real;
	static double *struct_fact_imaginary;
	static double *struct_fact_magnitude;
	
	static struct run_parameters *parameters;
	static int *parameters_size;
	
	static struct save_final_corr_parameters *distance_parameters;
	static struct save_final_corr_parameters *temp_parameters;
	static struct save_final_corr_parameters *corr_func_parameters;
	static struct save_final_corr_parameters *corr_length_parameters;
	static struct save_final_corr_parameters *wavenumber_parameters;
	static struct save_final_corr_parameters *temp_struct_fact_real_parameters;
	static struct save_final_corr_parameters *temp_struct_fact_imaginary_parameters;
	static struct save_final_corr_parameters *temp_struct_fact_magnitude_parameters;
	static struct save_final_corr_parameters *struct_fact_real_parameters;
	static struct save_final_corr_parameters *struct_fact_imaginary_parameters;
	static struct save_final_corr_parameters *struct_fact_magnitude_parameters;
	
	static int distance_x, max_distance;
	static int i, x, y, z, xlen, ylen, zlen, xylen;
	static int xj, yj, zj;
	static int wavenumber_k;
	
	static double sisj;
	
	switch (command)
	{
		case command_info: {printf("save_final_corr\n"); return result_continue;}
		case command_insert:
		{
			memcpy(&cmd_data, command_data, sizeof(struct save_final_corr_data));

			if (data_input(data, data_parameters, &parameters, &parameters_size, cmd_data.data_index_parameters, data_size)==1) return result_error;

			nxtimesnytimesnz=(parameters->xlen)*(parameters->ylen)*(parameters->zlen);

			return result_continue;
		}
		case command_begin:
		{
			xlen=parameters->xlen;
			ylen=parameters->ylen;
			zlen=parameters->zlen;
			
			xylen=xlen*ylen;
			
			max_distance=xlen/2;
			
			if (data_output(data, data_parameters, &distance, &distance_parameters, max_distance*sizeof(double), sizeof(struct save_final_corr_parameters), cmd_data.data_index_distance, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &temp, &temp_parameters, cmd_data.size*max_distance*sizeof(double), sizeof(struct save_final_corr_parameters), cmd_data.data_index_temp, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &corr_func, &corr_func_parameters, max_distance*sizeof(double), sizeof(struct save_final_corr_parameters), cmd_data.data_index_corr_func, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &corr_length, &corr_length_parameters, 2*sizeof(double), sizeof(struct save_final_corr_parameters), cmd_data.data_index_corr_length, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &wavenumber, &wavenumber_parameters, max_distance/2*sizeof(double), sizeof(struct save_final_corr_parameters), cmd_data.data_index_wavenumber, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &temp_struct_fact_real, &temp_struct_fact_real_parameters, cmd_data.size*max_distance/2*sizeof(double), sizeof(struct save_final_corr_parameters), cmd_data.data_index_temp_struct_fact_real, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &temp_struct_fact_imaginary, &temp_struct_fact_imaginary_parameters, cmd_data.size*max_distance/2*sizeof(double), sizeof(struct save_final_corr_parameters), cmd_data.data_index_temp_struct_fact_imaginary, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &temp_struct_fact_magnitude, &temp_struct_fact_magnitude_parameters, cmd_data.size*max_distance/2*sizeof(double), sizeof(struct save_final_corr_parameters), cmd_data.data_index_temp_struct_fact_magnitude, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &struct_fact_real, &struct_fact_real_parameters, max_distance/2*sizeof(double), sizeof(struct save_final_corr_parameters), cmd_data.data_index_struct_fact_real, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &struct_fact_imaginary, &struct_fact_imaginary_parameters, max_distance/2*sizeof(double), sizeof(struct save_final_corr_parameters), cmd_data.data_index_struct_fact_imaginary, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &struct_fact_magnitude, &struct_fact_magnitude_parameters, max_distance/2*sizeof(double), sizeof(struct save_final_corr_parameters), cmd_data.data_index_struct_fact_magnitude, data_size)==1) return result_error;

			for (distance_x=0; distance_x<max_distance; distance_x++)
			{
				*(distance+distance_x)=distance_x;
			}
			distance_parameters->size=sizeof(double)*max_distance;

			for (wavenumber_k=0; wavenumber_k<max_distance/2; wavenumber_k++)
			{
				*(wavenumber+wavenumber_k)=wavenumber_k/(double)(max_distance);
			}
			wavenumber_parameters->size=sizeof(double)*max_distance/2;

			memset (temp, 0, cmd_data.size*max_distance*sizeof(double));
			memset (corr_func, 0, max_distance*sizeof(double));
			memset (corr_length, 0, 2*sizeof(double));
			memset (temp_struct_fact_real, 0, cmd_data.size*max_distance/2*sizeof(double));
			memset (temp_struct_fact_imaginary, 0, cmd_data.size*max_distance/2*sizeof(double));
			memset (temp_struct_fact_magnitude, 0, cmd_data.size*max_distance/2*sizeof(double));
			memset (struct_fact_real, 0, max_distance/2*sizeof(double));
			memset (struct_fact_imaginary, 0, max_distance/2*sizeof(double));
			memset (struct_fact_magnitude, 0, max_distance/2*sizeof(double));

			temp_parameters->index=0;
			temp_parameters->size=0;
			
			corr_func_parameters->index=0;
			corr_func_parameters->size=0;
			
			corr_length_parameters->index=0;
			corr_length_parameters->size=2*sizeof(double);
			
			temp_struct_fact_real_parameters->index=0;
			temp_struct_fact_real_parameters->size=0;

			temp_struct_fact_imaginary_parameters->index=0;
			temp_struct_fact_imaginary_parameters->size=0;

			temp_struct_fact_magnitude_parameters->index=0;
			temp_struct_fact_magnitude_parameters->size=0;

			struct_fact_real_parameters->index=0;
			struct_fact_real_parameters->size=0;

			struct_fact_imaginary_parameters->index=0;
			struct_fact_imaginary_parameters->size=0;

			struct_fact_magnitude_parameters->index=0;
			struct_fact_magnitude_parameters->size=0;

			i=0;

			return result_continue;
		}
		case command_run:
		{
			// Compute the correlation for each value `distance' of the distance between spins.
			// `distance' ranges from 0 to xlen/2.
			for (distance_x=0; distance_x<max_distance; distance_x++)
			{
				sisj=0;
				
				for (z=0; z<zlen; z++)
				{
					for (y=0; y<ylen; y++)
					{
						for (x=0; x<xlen; x++)
						{
							// `sisj' is computed for three spins.
							// Spin `i' has coordinates x, y, z.
							
							// Determine the coordinates of spin j, accounting for the boundary conditions.
							xj=(x+distance_x)%xlen;
							yj=y;
							zj=z;
							
							// Compute `sisj' and add this value to the total.
							sisj+=(*(parameters->spins+x+y*xlen+z*xylen))*(*(parameters->spins+xj+yj*xlen+zj*xylen));

							// Determine the coordinates of spin j, accounting for the boundary conditions.
							xj=x;
							yj=(y+distance_x)%ylen;
							//zj=z;
							
							// Compute `sisj' and add this value to the total.
							sisj+=(*(parameters->spins+x+y*xlen+z*xylen))*(*(parameters->spins+xj+yj*xlen+zj*xylen));

							// Determine the coordinates of spin j, accounting for the boundary conditions.
							//xj=x;
							yj=y;
							zj=(z+distance_x)%zlen;
							
							// Compute `sisj' and add this value to the total.
							sisj+=(*(parameters->spins+x+y*xlen+z*xylen))*(*(parameters->spins+xj+yj*xlen+zj*xylen));
						}
					}
				}
				
				// Save the correlation for this value of `distance'.
				//*(temp+(temp_parameters->index)++)=fabs(sisj/(double)3/(double)nxtimesnytimesnz-(parameters->mag/(double)nxtimesnytimesnz)*(parameters->mag/(double)nxtimesnytimesnz));
				*(temp+(temp_parameters->index)++)=sisj/(double)3/(double)nxtimesnytimesnz;

				temp_parameters->size+=sizeof(double);
			}
			
			// Get the structure factor.
			for (wavenumber_k=0; wavenumber_k<max_distance/2; wavenumber_k++)
			{
				for (distance_x=0; distance_x<max_distance; distance_x++)
				{
					*(temp_struct_fact_real+i*max_distance/2+wavenumber_k)+=*(temp+i*max_distance+distance_x)*cos(-2*3.14159265358979*wavenumber_k/max_distance*distance_x);
					*(temp_struct_fact_imaginary+i*max_distance/2+wavenumber_k)+=*(temp+i*max_distance+distance_x)*sin(-2*3.14159265358979*wavenumber_k/max_distance*distance_x);
				}
				*(temp_struct_fact_magnitude+i*max_distance/2+wavenumber_k)=sqrt((*(temp_struct_fact_real+i*max_distance/2+wavenumber_k))*(*(temp_struct_fact_real+i*max_distance/2+wavenumber_k))+(*(temp_struct_fact_imaginary+i*max_distance/2+wavenumber_k))*(*(temp_struct_fact_imaginary+i*max_distance/2+wavenumber_k)))/(max_distance/2);
			}
			
			temp_struct_fact_real_parameters->size+=sizeof(double)*max_distance/2;
			temp_struct_fact_imaginary_parameters->size+=sizeof(double)*max_distance/2;
			temp_struct_fact_magnitude_parameters->size+=sizeof(double)*max_distance/2;
			
			i++;

			return result_continue;
		}
		case command_end:
		{
			// Get the correlation function averaged over all realizations.
			for (distance_x=0; distance_x<max_distance; distance_x++)
			{
				for (i=0; i<cmd_data.size; i++)
				{
					*(corr_func+(corr_func_parameters->index))+=*(temp+i*max_distance+distance_x);
				}
				
				(*(corr_func+(corr_func_parameters->index)))/=(double)cmd_data.size;
				
				(corr_func_parameters->index)++;
				corr_func_parameters->size+=sizeof(double);
			}
			
			// Get the correlation length.
			for (distance_x=0; distance_x<max_distance; distance_x++)
			{
				*corr_length+=distance_x*(*(corr_func+distance_x));
			}

			// Get the structure factor averaged over all realizations.
			for (wavenumber_k=0; wavenumber_k<max_distance/2; wavenumber_k++)
			{
				for (i=0; i<cmd_data.size; i++)
				{
					*(struct_fact_real+(struct_fact_real_parameters->index))+=*(temp_struct_fact_real+i*max_distance/2+wavenumber_k);
					*(struct_fact_imaginary+(struct_fact_imaginary_parameters->index))+=*(temp_struct_fact_imaginary+i*max_distance/2+wavenumber_k);
					*(struct_fact_magnitude+(struct_fact_magnitude_parameters->index))+=*(temp_struct_fact_magnitude+i*max_distance/2+wavenumber_k);
				}
				
				(*(struct_fact_real+(struct_fact_real_parameters->index)))/=(double)cmd_data.size;
				(*(struct_fact_imaginary+(struct_fact_imaginary_parameters->index)))/=(double)cmd_data.size;
				(*(struct_fact_magnitude+(struct_fact_magnitude_parameters->index)))/=(double)cmd_data.size;
				
				(struct_fact_real_parameters->index)++;
				struct_fact_real_parameters->size+=sizeof(double);

				(struct_fact_imaginary_parameters->index)++;
				struct_fact_imaginary_parameters->size+=sizeof(double);

				(struct_fact_magnitude_parameters->index)++;
				struct_fact_magnitude_parameters->size+=sizeof(double);
			}

			return result_continue;
		}
		default: return result_continue;
	}
}

short int save_final_corr_3d(short int command, struct save_final_corr_3d_data *command_data, void *data[], void *data_parameters[], short int data_size)
{
	static struct save_final_corr_3d_data cmd_data;

	static int nxtimesnytimesnz;
	
	static double *corr_func;
	static double *struct_fact_real;
	static double *struct_fact_imaginary;
	static double *struct_fact;
	static double *corr_func_minus_m_avg_sq;
	static double *struct_fact_real_minus_m_avg_sq;
	static double *struct_fact_imaginary_minus_m_avg_sq;
	static double *struct_fact_minus_m_avg_sq;
	
	static struct run_parameters *parameters;
	static int *parameters_size;
	
	static struct save_final_corr_3d_parameters *corr_func_parameters;
	static struct save_final_corr_3d_parameters *struct_fact_real_parameters;
	static struct save_final_corr_3d_parameters *struct_fact_imaginary_parameters;
	static struct save_final_corr_3d_parameters *struct_fact_parameters;
	static struct save_final_corr_3d_parameters *corr_func_minus_m_avg_sq_parameters;
	static struct save_final_corr_3d_parameters *struct_fact_real_minus_m_avg_sq_parameters;
	static struct save_final_corr_3d_parameters *struct_fact_imaginary_minus_m_avg_sq_parameters;
	static struct save_final_corr_3d_parameters *struct_fact_minus_m_avg_sq_parameters;
	
	static int max_distance;
	static int r_x;
	static int r_y;
	static int r_z;
	static int k_x;
	static int k_y;
	static int k_z;
	static int i, x, y, z, xlen, ylen, zlen, xylen;
	static int xj, yj, zj;
	
	static double *temp;
	static double *temp_minus_m_avg_sq;

	static double m_avg_sq;

	switch (command)
	{
		case command_info: {printf("save_final_corr_3d\n"); return result_continue;}
		case command_insert:
		{
			memcpy(&cmd_data, command_data, sizeof(struct save_final_corr_data));

			if (data_input(data, data_parameters, &parameters, &parameters_size, cmd_data.data_index_parameters, data_size)==1) return result_error;

			xlen=parameters->xlen;
			ylen=parameters->ylen;
			zlen=parameters->zlen;
			
			xylen=xlen*ylen;
			
			nxtimesnytimesnz=(parameters->xlen)*(parameters->ylen)*(parameters->zlen);

			max_distance=xlen/2;
			
			temp=(double*)malloc(sizeof(double)*max_distance*max_distance*max_distance);
			temp_minus_m_avg_sq=(double*)malloc(sizeof(double)*max_distance*max_distance*max_distance);

			return result_continue;
		}
		case command_begin:
		{
			if (data_output(data, data_parameters, &corr_func, &corr_func_parameters, sizeof(double)*max_distance*max_distance*max_distance, sizeof(struct save_final_corr_3d_parameters), cmd_data.data_index_corr_func, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &corr_func_minus_m_avg_sq, &corr_func_minus_m_avg_sq_parameters, sizeof(double)*max_distance*max_distance*max_distance, sizeof(struct save_final_corr_3d_parameters), cmd_data.data_index_corr_func_minus_m_avg_sq, data_size)==1) return result_error;

			if (data_output(data, data_parameters, &struct_fact_real, &struct_fact_real_parameters, sizeof(double)*max_distance*max_distance*max_distance, sizeof(struct save_final_corr_3d_parameters), cmd_data.data_index_struct_fact_real, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &struct_fact_real_minus_m_avg_sq, &struct_fact_real_minus_m_avg_sq_parameters, sizeof(double)*max_distance*max_distance*max_distance, sizeof(struct save_final_corr_3d_parameters), cmd_data.data_index_struct_fact_real_minus_m_avg_sq, data_size)==1) return result_error;

			if (data_output(data, data_parameters, &struct_fact_imaginary, &struct_fact_imaginary_parameters, sizeof(double)*max_distance*max_distance*max_distance, sizeof(struct save_final_corr_3d_parameters), cmd_data.data_index_struct_fact_imaginary, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &struct_fact_imaginary_minus_m_avg_sq, &struct_fact_imaginary_minus_m_avg_sq_parameters, sizeof(double)*max_distance*max_distance*max_distance, sizeof(struct save_final_corr_3d_parameters), cmd_data.data_index_struct_fact_imaginary_minus_m_avg_sq, data_size)==1) return result_error;

			if (data_output(data, data_parameters, &struct_fact, &struct_fact_parameters, sizeof(double)*max_distance*max_distance*max_distance, sizeof(struct save_final_corr_3d_parameters), cmd_data.data_index_struct_fact, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &struct_fact_minus_m_avg_sq, &struct_fact_minus_m_avg_sq_parameters, sizeof(double)*max_distance*max_distance*max_distance, sizeof(struct save_final_corr_3d_parameters), cmd_data.data_index_struct_fact_minus_m_avg_sq, data_size)==1) return result_error;

			memset (corr_func, 0, max_distance*max_distance*max_distance*sizeof(double));
			memset (corr_func_minus_m_avg_sq, 0, max_distance*max_distance*max_distance*sizeof(double));

			memset (struct_fact_real, 0, max_distance*max_distance*max_distance*sizeof(double));
			memset (struct_fact_real_minus_m_avg_sq, 0, max_distance*max_distance*max_distance*sizeof(double));

			memset (struct_fact_imaginary, 0, max_distance*max_distance*max_distance*sizeof(double));
			memset (struct_fact_imaginary_minus_m_avg_sq, 0, max_distance*max_distance*max_distance*sizeof(double));

			memset (struct_fact, 0, max_distance*max_distance*max_distance*sizeof(double));
			memset (struct_fact_minus_m_avg_sq, 0, max_distance*max_distance*max_distance*sizeof(double));

			corr_func_parameters->index=0;
			corr_func_parameters->size=sizeof(double)*max_distance*max_distance*max_distance;
			corr_func_minus_m_avg_sq_parameters->index=0;
			corr_func_minus_m_avg_sq_parameters->size=sizeof(double)*max_distance*max_distance*max_distance;

			struct_fact_real_parameters->index=0;
			struct_fact_real_parameters->size=sizeof(double)*max_distance*max_distance*max_distance;
			struct_fact_real_minus_m_avg_sq_parameters->index=0;
			struct_fact_real_minus_m_avg_sq_parameters->size=sizeof(double)*max_distance*max_distance*max_distance;

			struct_fact_imaginary_parameters->index=0;
			struct_fact_imaginary_parameters->size=sizeof(double)*max_distance*max_distance*max_distance;
			struct_fact_imaginary_minus_m_avg_sq_parameters->index=0;
			struct_fact_imaginary_minus_m_avg_sq_parameters->size=sizeof(double)*max_distance*max_distance*max_distance;

			struct_fact_parameters->index=0;
			struct_fact_parameters->size=sizeof(double)*max_distance*max_distance*max_distance;
			struct_fact_minus_m_avg_sq_parameters->index=0;
			struct_fact_minus_m_avg_sq_parameters->size=sizeof(double)*max_distance*max_distance*max_distance;

			i=0;

			return result_continue;
		}
		case command_run:
		{
			memset (temp, 0, max_distance*max_distance*max_distance*sizeof(double));

			m_avg_sq=((parameters->mag)/(double)nxtimesnytimesnz)*((parameters->mag)/(double)nxtimesnytimesnz);

			// Compute the correlation for each vector `r'.
			for (r_z=0; r_z<max_distance; r_z++)
			{
				for (r_y=0; r_y<max_distance; r_y++)
				{
					for (r_x=0; r_x<max_distance; r_x++)
					{
						for (z=0; z<zlen; z++)
						{
							for (y=0; y<ylen; y++)
							{
								for (x=0; x<xlen; x++)
								{
									// Spin `i' has coordinates x, y, z.
									// Spin `j' has coordinates x+r_x, y+r_y, z+r_z.
									
									// Determine the coordinates of spin j, accounting for the boundary conditions.
									xj=(x+r_x)%xlen;
									yj=(y+r_y)%ylen;
									zj=(z+r_z)%zlen;
									
									// Update the correlation for the current realization.
									*(temp+r_x+r_y*max_distance+r_z*max_distance*max_distance)+=(*(parameters->spins+x+y*xlen+z*xylen))*(*(parameters->spins+xj+yj*xlen+zj*xylen));
								}
							}
						}

						// Normalize.
						// Also subtract the average of the squared magnetization from each correlation.
						*(temp+r_x+r_y*max_distance+r_z*max_distance*max_distance)/=nxtimesnytimesnz;
						*(temp_minus_m_avg_sq+r_x+r_y*max_distance+r_z*max_distance*max_distance)=*(temp+r_x+r_y*max_distance+r_z*max_distance*max_distance)-m_avg_sq;

						// Update the correlation over all realizations.
						*(corr_func+r_x+r_y*max_distance+r_z*max_distance*max_distance)+=*(temp+r_x+r_y*max_distance+r_z*max_distance*max_distance);
						*(corr_func_minus_m_avg_sq+r_x+r_y*max_distance+r_z*max_distance*max_distance)+=*(temp_minus_m_avg_sq+r_x+r_y*max_distance+r_z*max_distance*max_distance);
					}
				}
			}
		
			// Compute the structure factor.
			for (k_z=0; k_z<max_distance; k_z++)
			{
				for (k_y=0; k_y<max_distance; k_y++)
				{
					for (k_x=0; k_x<max_distance; k_x++)
					{
						for (r_z=0; r_z<max_distance; r_z++)
						{
							for (r_y=0; r_y<max_distance; r_y++)
							{
								for (r_x=0; r_x<max_distance; r_x++)
								{
									*(struct_fact_real+k_x+k_y*max_distance+k_z*max_distance*max_distance)+=*(temp+r_x+r_y*max_distance+r_z*max_distance*max_distance)*cos(-2*3.14159265358979*(k_x*r_x+k_y*r_y+k_z*r_z)/(double)max_distance);
									*(struct_fact_imaginary+k_x+k_y*max_distance+k_z*max_distance*max_distance)+=*(temp+r_x+r_y*max_distance+r_z*max_distance*max_distance)*sin(-2*3.14159265358979*(k_x*r_x+k_y*r_y+k_z*r_z)/(double)max_distance);

									*(struct_fact_real_minus_m_avg_sq+k_x+k_y*max_distance+k_z*max_distance*max_distance)+=*(temp_minus_m_avg_sq+r_x+r_y*max_distance+r_z*max_distance*max_distance)*cos(-2*3.14159265358979*(k_x*r_x+k_y*r_y+k_z*r_z)/(double)max_distance);
									*(struct_fact_imaginary_minus_m_avg_sq+k_x+k_y*max_distance+k_z*max_distance*max_distance)+=*(temp_minus_m_avg_sq+r_x+r_y*max_distance+r_z*max_distance*max_distance)*sin(-2*3.14159265358979*(k_x*r_x+k_y*r_y+k_z*r_z)/(double)max_distance);
								}
							}
						}
					}
				}
			}

			return result_continue;
		}
		case command_end:
		{
			// Average the correlation function over all realizations.
			for (r_z=0; r_z<max_distance; r_z++)
			{
				for (r_y=0; r_y<max_distance; r_y++)
				{
					for (r_x=0; r_x<max_distance; r_x++)
					{
						*(corr_func+r_x+r_y*max_distance+r_z*max_distance*max_distance)/=cmd_data.size;

						*(corr_func_minus_m_avg_sq+r_x+r_y*max_distance+r_z*max_distance*max_distance)/=cmd_data.size;
					}
				}
			}

			// Average the structure factor over all realizations, and compute the magnitude of the structure factor..
			for (k_z=0; k_z<max_distance; k_z++)
			{
				for (k_y=0; k_y<max_distance; k_y++)
				{
					for (k_x=0; k_x<max_distance; k_x++)
					{
						*(struct_fact_real+k_x+k_y*max_distance+k_z*max_distance*max_distance)/=cmd_data.size;
						*(struct_fact_imaginary+k_x+k_y*max_distance+k_z*max_distance*max_distance)/=cmd_data.size;
						*(struct_fact+k_x+k_y*max_distance+k_z*max_distance*max_distance)=sqrt((*(struct_fact_real+k_x+k_y*max_distance+k_z*max_distance*max_distance))*(*(struct_fact_real+k_x+k_y*max_distance+k_z*max_distance*max_distance))+(*(struct_fact_imaginary+k_x+k_y*max_distance+k_z*max_distance*max_distance))*(*(struct_fact_imaginary+k_x+k_y*max_distance+k_z*max_distance*max_distance)));

						*(struct_fact_real_minus_m_avg_sq+k_x+k_y*max_distance+k_z*max_distance*max_distance)/=cmd_data.size;
						*(struct_fact_imaginary_minus_m_avg_sq+k_x+k_y*max_distance+k_z*max_distance*max_distance)/=cmd_data.size;
						*(struct_fact_minus_m_avg_sq+k_x+k_y*max_distance+k_z*max_distance*max_distance)=sqrt((*(struct_fact_real_minus_m_avg_sq+k_x+k_y*max_distance+k_z*max_distance*max_distance))*(*(struct_fact_real_minus_m_avg_sq+k_x+k_y*max_distance+k_z*max_distance*max_distance))+(*(struct_fact_imaginary_minus_m_avg_sq+k_x+k_y*max_distance+k_z*max_distance*max_distance))*(*(struct_fact_imaginary_minus_m_avg_sq+k_x+k_y*max_distance+k_z*max_distance*max_distance)));
					}
				}
			}

			return result_continue;
		}
		default: return result_continue;
	}
}

short int save_final_energy(short int command, struct save_final_energy_data *command_data, void *data[], void *data_parameters[], short int data_size)
{
	static struct save_final_energy_data cmd_data;
	
	static double *final_energy;

	static struct run_parameters *parameters;
	static int *parameters_size;
	
	static struct save_final_energy_parameters *final_energy_parameters;

	switch (command)
	{
		case command_info: {printf("save_final_energy\n"); return result_continue;}
		case command_insert:
		{
			memcpy(&cmd_data, command_data, sizeof(struct save_final_energy_data));
			
			return result_continue;
		}
		case command_begin:
		{
			if (data_input(data, data_parameters, &parameters, &parameters_size, cmd_data.data_index_parameters, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &final_energy, &final_energy_parameters, cmd_data.size*sizeof(double), sizeof(struct save_final_energy_parameters), cmd_data.data_index_final_energy, data_size)==1) return result_error;
			
			final_energy_parameters->index=0;
			final_energy_parameters->size=0;
			
			return result_continue;
		}
		case command_run:
		{
			*(final_energy+(final_energy_parameters->index))=parameters->energy;
			
			(final_energy_parameters->index)++;
			final_energy_parameters->size+=sizeof(double);

			return result_continue;
		}
		default: return result_continue;
	}
}

short int save_final_energy_drop(short int command, struct save_final_energy_drop_data *command_data, void *data[], void *data_parameters[], short int data_size)
{
	static struct save_final_energy_drop_data cmd_data;
	
	static struct run_parameters *parameters;
	static int *parameters_size;
	
	static double *location_x;
	static struct save_final_energy_drop_parameters *location_x_parameters;

	static double *location_y;
	static struct save_final_energy_drop_parameters *location_y_parameters;

	static double *location_z;
	static struct save_final_energy_drop_parameters *location_z_parameters;

	static double *sign;
	static struct save_final_energy_drop_parameters *sign_parameters;

	static int x, y, z;

	switch (command)
	{
		case command_info: {printf("save_final_energy_drop\n"); return result_continue;}
		case command_insert:
		{
			memcpy(&cmd_data, command_data, sizeof(struct save_final_energy_drop_data));
			
			return result_continue;
		}
		case command_begin:
		{
			if (data_input(data, data_parameters, &parameters, &parameters_size, cmd_data.data_index_parameters, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &location_x, &location_x_parameters, cmd_data.size*sizeof(double), sizeof(struct save_final_energy_drop_parameters), cmd_data.data_index_location_x, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &location_y, &location_y_parameters, cmd_data.size*sizeof(double), sizeof(struct save_final_energy_drop_parameters), cmd_data.data_index_location_y, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &location_z, &location_z_parameters, cmd_data.size*sizeof(double), sizeof(struct save_final_energy_drop_parameters), cmd_data.data_index_location_z, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &sign, &sign_parameters, cmd_data.size*sizeof(double), sizeof(struct save_final_energy_drop_parameters), cmd_data.data_index_sign, data_size)==1) return result_error;
			
			location_x_parameters->index=0;
			location_x_parameters->size=0;
			
			location_y_parameters->index=0;
			location_y_parameters->size=0;
			
			location_z_parameters->index=0;
			location_z_parameters->size=0;
			
			sign_parameters->index=0;
			sign_parameters->size=0;
			
			return result_continue;
		}
		case command_run:
		{
			z=(int)((parameters->coordinate)/(parameters->xlen)/(parameters->ylen));
			y=(int)(((parameters->coordinate)-z*(parameters->xlen)*(parameters->ylen))/(parameters->xlen));
			x=(int)((parameters->coordinate)-z*(parameters->xlen)*(parameters->ylen)-y*(parameters->xlen));

			*(location_x+(location_x_parameters->index))=(double)x;
			
			(location_x_parameters->index)++;
			location_x_parameters->size+=sizeof(double);

			*(location_y+(location_y_parameters->index))=(double)y;
			
			(location_y_parameters->index)++;
			location_y_parameters->size+=sizeof(double);

			*(location_z+(location_z_parameters->index))=(double)z;
			
			(location_z_parameters->index)++;
			location_z_parameters->size+=sizeof(double);

			*(sign+(sign_parameters->index))=parameters->move;
			
			(sign_parameters->index)++;
			sign_parameters->size+=sizeof(double);

			return result_continue;
		}
		default: return result_continue;
	}
}

short int save_final_mag(short int command, struct save_final_mag_data *command_data, void *data[], void *data_parameters[], short int data_size)
{
	static struct save_final_mag_data cmd_data;
	
	static double *final_mag;

	static struct run_parameters *parameters;
	static int *parameters_size;
	
	static struct save_final_mag_parameters *final_mag_parameters;

	switch (command)
	{
		case command_info: {printf("save_final_mag\n"); return result_continue;}
		case command_insert:
		{
			memcpy(&cmd_data, command_data, sizeof(struct save_final_mag_data));
			
			return result_continue;
		}
		case command_begin:
		{
			if (data_input(data, data_parameters, &parameters, &parameters_size, cmd_data.data_index_parameters, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &final_mag, &final_mag_parameters, cmd_data.size*sizeof(double), sizeof(struct save_final_mag_parameters), cmd_data.data_index_final_mag, data_size)==1) return result_error;
			
			final_mag_parameters->index=0;
			final_mag_parameters->size=0;
			
			return result_continue;
		}
		case command_run:
		{
			*(final_mag+(final_mag_parameters->index))=(double)parameters->mag;
			
			(final_mag_parameters->index)++;
			final_mag_parameters->size+=sizeof(double);

			return result_continue;
		}
		default: return result_continue;
	}
}

short int save_final_mag_abs(short int command, struct save_final_mag_abs_data *command_data, void *data[], void *data_parameters[], short int data_size)
{
	static struct save_final_mag_abs_data cmd_data;
	
	static double *final_mag_abs;

	static struct run_parameters *parameters;
	static int *parameters_size;
	
	static struct save_final_mag_abs_parameters *final_mag_abs_parameters;

	switch (command)
	{
		case command_info: {printf("save_final_mag_abs\n"); return result_continue;}
		case command_insert:
		{
			memcpy(&cmd_data, command_data, sizeof(struct save_final_mag_abs_data));
			
			return result_continue;
		}
		case command_begin:
		{
			if (data_input(data, data_parameters, &parameters, &parameters_size, cmd_data.data_index_parameters, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &final_mag_abs, &final_mag_abs_parameters, cmd_data.size*sizeof(double), sizeof(struct save_final_mag_abs_parameters), cmd_data.data_index_final_mag, data_size)==1) return result_error;
			
			final_mag_abs_parameters->index=0;
			final_mag_abs_parameters->size=0;
			
			return result_continue;
		}
		case command_run:
		{
			*(final_mag_abs+(final_mag_abs_parameters->index))=(double)abs(parameters->mag);
			
			(final_mag_abs_parameters->index)++;
			final_mag_abs_parameters->size+=sizeof(double);

			return result_continue;
		}
		default: return result_continue;
	}
}

short int save_final_steps(short int command, struct save_final_steps_data *command_data, void *data[], void *data_parameters[], short int data_size)
{
	static struct save_final_steps_data cmd_data;
	
	static double *final_steps;

	static struct run_parameters *parameters;
	static int *parameters_size;
	
	static struct save_final_steps_parameters *final_steps_parameters;

	static int i, mag;
	
	switch (command)
	{
		case command_info: {printf("save_final_steps\n"); return result_continue;}
		case command_insert:
		{
			memcpy(&cmd_data, command_data, sizeof(struct save_final_steps_data));
			
			return result_continue;
		}
		case command_begin:
		{
			if (data_input(data, data_parameters, &parameters, &parameters_size, cmd_data.data_index_parameters, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &final_steps, &final_steps_parameters, cmd_data.size*sizeof(double), sizeof(struct save_final_steps_parameters), cmd_data.data_index_final_steps, data_size)==1) return result_error;
			
			final_steps_parameters->index=0;
			final_steps_parameters->size=0;
			
			return result_continue;
		}
		case command_run:
		{
			*(final_steps+(final_steps_parameters->index))=(double)(parameters->steps);
			
			(final_steps_parameters->index)++;
			final_steps_parameters->size+=sizeof(double);

			return result_continue;
		}
		default: return result_continue;
	}
}

short int save_final_time(short int command, struct save_final_time_data *command_data, void *data[], void *data_parameters[], short int data_size)
{
	static struct save_final_time_data cmd_data;
	
	static double *final_time;

	static struct run_parameters *parameters;
	static int *parameters_size;
	
	static struct save_final_time_parameters *final_time_parameters;

	static int i, mag;
	
	switch (command)
	{
		case command_info: {printf("save_final_time\n"); return result_continue;}
		case command_insert:
		{
			memcpy(&cmd_data, command_data, sizeof(struct save_final_time_data));
			
			return result_continue;
		}
		case command_begin:
		{
			if (data_input(data, data_parameters, &parameters, &parameters_size, cmd_data.data_index_parameters, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &final_time, &final_time_parameters, cmd_data.size*sizeof(double), sizeof(struct save_final_time_parameters), cmd_data.data_index_final_time, data_size)==1) return result_error;
			
			final_time_parameters->index=0;
			final_time_parameters->size=0;
			
			return result_continue;
		}
		case command_run:
		{
			*(final_time+(final_time_parameters->index))=parameters->time;
			
			(final_time_parameters->index)++;
			final_time_parameters->size+=sizeof(double);

			return result_continue;
		}
		default: return result_continue;
	}
}

short int save_increment_T(short int command, struct save_increment_T_data *command_data, void *data[], void *data_parameters[], short int data_size)
{
	static struct save_increment_T_data cmd_data;
	
	static struct run_parameters *parameters;
	static int *parameters_size;
	
	switch (command)
	{
		case command_info: {printf("save_increment_T\n"); return result_continue;}
		case command_insert:
		{
			memcpy(&cmd_data, command_data, sizeof(struct save_increment_T_data));
			
			return result_continue;
		}
		case command_begin:
		{
			if (data_input(data, data_parameters, &parameters, &parameters_size, cmd_data.data_index_parameters, data_size)==1) return result_error;
			
			return result_continue;
		}
		case command_run:
		{
			parameters->temp+=cmd_data.increment;

			return result_continue;
		}
		default: return result_continue;
	}
}

short int save_percolation(short int command, struct save_perc_data *command_data, void *data[], void *data_parameters[], short int data_size)
{
	static short int data_index_max_perc;
	static short int data_index_perc_x;
	static short int data_index_perc_y;
	static short int data_index_perc_z;
	static short int data_index_equilibrium;

	static struct run_parameters *parameters;
	static int *parameters_size;

	static double *max_perc;
	static double *perc_x;
	static double *perc_y;
	static double *perc_z;
	static double *equilibrium;
	
	static short int maximum_percolation;
	static short int percolation_in_x, percolation_in_y, percolation_in_z;
	
	static int i, count, nxtimesny, nxtimesnytimesnz;
	
	static int j, x, y, z, test_x, test_y, test_z;
	
	static short int *x_occupied, *y_occupied, *z_occupied;

	static int *lattice;
	static struct cluster_stats *cluster_list;
	static short int *cluster_spins;
	static struct cluster_topology cluster_topology;
	
	static struct save_perc_data cmd_data;
	static struct save_perc_parameters *a_max_perc;
	static struct save_perc_parameters *a_perc_x;
	static struct save_perc_parameters *a_perc_y;
	static struct save_perc_parameters *a_perc_z;
	static struct save_perc_parameters *a_equilibrium;
	
	static short int one_cluster_percolates;
	static int cluster_perc;
	
	switch (command)
	{
		case command_info: {printf("save_percolation\n"); return result_continue;}
		case command_insert:
		{
			memcpy(&cmd_data, command_data, sizeof(struct save_perc_data));

			if (data_input(data, data_parameters, &parameters, &parameters_size, cmd_data.data_index_parameters, data_size)==1) return result_error;

			nxtimesny=(parameters->xlen)*(parameters->ylen);
			nxtimesnytimesnz=(parameters->xlen)*(parameters->ylen)*(parameters->zlen);

			lattice=(int*)malloc (sizeof(int)*nxtimesnytimesnz);
			cluster_list=(struct cluster_stats*)malloc (sizeof(struct cluster_stats)*nxtimesnytimesnz);
			cluster_spins=(short int*)malloc (sizeof(short int)*nxtimesnytimesnz);
			
			x_occupied=(short int*)malloc (sizeof(short int)*(parameters->xlen));
			y_occupied=(short int*)malloc (sizeof(short int)*(parameters->ylen));
			z_occupied=(short int*)malloc (sizeof(short int)*(parameters->zlen));
			
			return result_continue;
		}
		case command_begin:
		{
			if ((parameters->xlen)*(parameters->ylen)*(parameters->zlen)!=nxtimesnytimesnz)
			{
				nxtimesnytimesnz=(parameters->xlen)*(parameters->ylen)*(parameters->zlen);

				lattice=(int*)realloc (lattice, sizeof(int)*nxtimesnytimesnz);
				cluster_list=(struct cluster_stats*)realloc (cluster_list, sizeof(struct cluster_stats)*nxtimesnytimesnz);
				cluster_spins=(short int*)realloc (cluster_spins, sizeof(short int)*nxtimesnytimesnz);
			}
			
			data_index_max_perc=cmd_data.data_index_max_perc;
			data_index_perc_x=cmd_data.data_index_perc_x;
			data_index_perc_y=cmd_data.data_index_perc_y;
			data_index_perc_z=cmd_data.data_index_perc_z;
			data_index_equilibrium=cmd_data.data_index_equilibrium;
			
			if (data_output(data, data_parameters, &max_perc, &a_max_perc, cmd_data.size*sizeof(double), sizeof(struct save_perc_parameters), data_index_max_perc, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &perc_x, &a_perc_x, cmd_data.size*sizeof(double), sizeof(struct save_perc_parameters), data_index_perc_x, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &perc_y, &a_perc_y, cmd_data.size*sizeof(double), sizeof(struct save_perc_parameters), data_index_perc_y, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &perc_z, &a_perc_z, cmd_data.size*sizeof(double), sizeof(struct save_perc_parameters), data_index_perc_z, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &equilibrium, &a_equilibrium, cmd_data.size*sizeof(double), sizeof(struct save_perc_parameters), data_index_equilibrium, data_size)==1) return result_error;
			
			a_max_perc->index=0;
			a_max_perc->size=0;
			
			a_perc_x->index=0;
			a_perc_x->size=0;
			
			a_perc_y->index=0;
			a_perc_y->size=0;
			
			a_perc_z->index=0;
			a_perc_z->size=0;
			
			a_equilibrium->index=0;
			a_equilibrium->size=0;
			
			return result_continue;
		}
		case command_delete:
		{
			free (z_occupied);
			free (y_occupied);
			free (x_occupied);
			free (cluster_spins);
			free (cluster_list);
			free (lattice);
			return result_continue;
		}
		case command_run:
		{
			// Label the clusters.
			clusters (parameters, lattice, parameters->spins);

			// Get cluster statistics.
			cluster_stats (parameters, cluster_list, lattice, parameters->spins);

			maximum_percolation=0;
			percolation_in_x=0; percolation_in_y=0; percolation_in_z=0;
			
			// If one cluster percolates in at least one direction, 'cluster_perc' is
			// set to the value of `i'.
			// If two clusters each percolate in at least one direction, the system
			// is assumed to have not reached equilibrium.
			one_cluster_percolates=0;
			cluster_perc=0;
			
			// Determine how each cluster percolates.
			i=0;
			do
			{
				test_x=0; test_y=0; test_z=0;
				
				// Get the spins that are in the cluster.
				save_cluster_spins (parameters, cluster_spins, i, cluster_list, lattice);
				
				// Initialize these arrays to zero.
				for (j=0; j<(parameters->xlen); j++)
				{
					*(x_occupied+j)=0;
				}
				for (j=0; j<(parameters->ylen); j++)
				{
					*(y_occupied+j)=0;
				}
				for (j=0; j<(parameters->zlen); j++)
				{
					*(z_occupied+j)=0;
				}
				
				for (j=0; j<nxtimesnytimesnz; j++)
				{
					z=(int)(j/nxtimesny);
					y=(int)((j-z*nxtimesny)/(parameters->xlen));
					x=(int)(j-z*nxtimesny-y*(parameters->xlen));
					
					if (*(cluster_spins+j)==1)
					{
						if (*(x_occupied+x)==0) *(x_occupied+x)=1;
						if (*(y_occupied+y)==0) *(y_occupied+y)=1;
						if (*(z_occupied+z)==0) *(z_occupied+z)=1;
					}
				}
				
				for (j=0; j<(parameters->xlen); j++)
				{
					if (*(x_occupied+j)==1) test_x++;
				}
				// If 'test_x' contains the maximum possible value, then
				// the cluster percolates in the x-direction. Set 'percolation_in_x'
				// to '1', and '1' gets written to the 'perc_x' array.
				// Otherwise, '0' gets written to the 'perc_x' array.
				//
				// The same analysis is done for the y and z directions.
				//
				if (test_x==parameters->xlen)
				{
					percolation_in_x=1;
					if (one_cluster_percolates==0)
					{
						one_cluster_percolates=1;
						cluster_perc=i;
					}
					else if (one_cluster_percolates==1 && i>cluster_perc)
					{
						one_cluster_percolates=2;
					}
				}

				for (j=0; j<(parameters->ylen); j++)
				{
					if (*(y_occupied+j)==1) test_y++;
				}
				if (test_y==parameters->ylen)
				{
					percolation_in_y=1;
					if (one_cluster_percolates==0)
					{
						one_cluster_percolates=1;
						cluster_perc=i;
					}
					else if (one_cluster_percolates==1 && i>cluster_perc)
					{
						one_cluster_percolates=2;
					}
				}

				for (j=0; j<(parameters->zlen); j++)
				{
					if (*(z_occupied+j)==1) test_z++;
				}
				if (test_z==parameters->zlen)
				{
					percolation_in_z=1;
					if (one_cluster_percolates==0)
					{
						one_cluster_percolates=1;
						cluster_perc=i;
					}
					else if (one_cluster_percolates==1 && i>cluster_perc)
					{
						one_cluster_percolates=2;
					}
				}
				
				// If this cluster percolates in more directions than any previous cluster,
				// update 'maximum_percolation'.
				if (maximum_percolation<3 &&
					(test_x==parameters->xlen &&
					test_y==parameters->ylen &&
					test_z==parameters->zlen))
				{
					maximum_percolation=3;
				}
				else if (maximum_percolation<2 &&
					((test_x==parameters->xlen &&
					test_y==parameters->ylen) ||
					(test_y==parameters->ylen &&
					test_z==parameters->zlen) ||
					(test_z==parameters->zlen &&
					test_x==parameters->xlen)))
				{
					maximum_percolation=2;
				}
				else if (maximum_percolation<1 &&
					(test_x==parameters->xlen ||
					test_y==parameters->ylen ||
					test_z==parameters->zlen))
				{
					maximum_percolation=1;
				}
			}
			while (i<nxtimesnytimesnz-1 && (cluster_list+(++i))->number_of_spins>0);

			// Save the maximum percolation among all clusters.
			*(max_perc+(a_max_perc->index)++)=(double)maximum_percolation;
			a_max_perc->size+=sizeof(double);

			// '1' gets written if one of the clusters percolates in the x direction; '0' otherwise.
			*(perc_x+(a_perc_x->index)++)=(double)percolation_in_x;
			a_perc_x->size+=sizeof(double);

			// '1' gets written if one of the clusters percolates in the y direction; '0' otherwise.
			*(perc_y+(a_perc_y->index)++)=(double)percolation_in_y;
			a_perc_y->size+=sizeof(double);

			// '1' gets written if one of the clusters percolates in the z direction; '0' otherwise.
			*(perc_z+(a_perc_z->index)++)=(double)percolation_in_z;
			a_perc_z->size+=sizeof(double);
			
			// '1' gets written if the system reaches equilibrium; '0' otherwise.
			if (one_cluster_percolates==2) *(equilibrium+(a_equilibrium->index)++)=0;
			else *(equilibrium+(a_equilibrium->index)++)=1;
			a_equilibrium->size+=sizeof(double);

			return result_continue;
		}
		default: return result_continue;
	}
}

short int save_seed(short int command, struct save_seed_data *command_data, void *data[], void *data_parameters[], short int data_size)
{
	static struct save_seed_data cmd_data;
	
	static double *seed_low;
	static double *seed_high;

	static unsigned long int num2pow32;

	static struct rng_struct *rng_struct;
	static int *rng_struct_size;
	
	static struct save_seed_parameters *seed_low_parameters;
	static struct save_seed_parameters *seed_high_parameters;

	switch (command)
	{
		case command_info: {printf("save_seed\n"); return result_continue;}
		case command_insert:
		{
			memcpy(&cmd_data, command_data, sizeof(struct save_seed_data));

			num2pow32=pow(2,16)*pow(2,16);

			return result_continue;
		}
		case command_begin:
		{
			if (data_input(data, data_parameters, &rng_struct, &rng_struct_size, cmd_data.data_index_rng, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &seed_low, &seed_low_parameters, cmd_data.size*sizeof(double), sizeof(struct save_seed_parameters), cmd_data.data_index_low, data_size)==1) return result_error;
			if (data_output(data, data_parameters, &seed_high, &seed_high_parameters, cmd_data.size*sizeof(double), sizeof(struct save_seed_parameters), cmd_data.data_index_high, data_size)==1) return result_error;
			
			seed_low_parameters->index=0;
			seed_low_parameters->size=0;
			
			seed_high_parameters->index=0;
			seed_high_parameters->size=0;

			return result_continue;
		}
		case command_run:
		{
			*(seed_low+(seed_low_parameters->index))=(double)((rng_struct->seed)%num2pow32);
			*(seed_high+(seed_high_parameters->index))=(double)((rng_struct->seed)/num2pow32);
			
			(seed_low_parameters->index)++;
			(seed_high_parameters->index)++;
			
			seed_low_parameters->size+=sizeof(double);
			seed_high_parameters->size+=sizeof(double);

			return result_continue;
		}
		default: return result_continue;
	}
}

